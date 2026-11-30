#include "Smp.h"
#include "X64Components.h"
#include "../../libs/collections/KMemory.h"
#include "../../core/memory/KernelMemoryManager.h"

extern X64Components x64;

Smp::Smp() {}

void Smp::initialized() {
    countIoApic   = 0;
    countProcessors = 0;
    if (initFromAcpi()) {
        if (x64.log) x64.log->printf("SMP via ACPI MADT /n");
        return;
    }
    if (getmpFloatingPointStruct()) {
        MpConfigTable *ptrmpConfigTable = (MpConfigTable*) mpFloatingPointStruct.tableConfig;
        if (ptrmpConfigTable->signature == 0x504D4350 && checksum((char*) ptrmpConfigTable, sizeof(ptrmpConfigTable->length)) == 0) {
            kMemory.memcpy((char*) &mpConfigTable, (char*) mpFloatingPointStruct.tableConfig, sizeof(MpConfigTable));
            if (x64.log) x64.log->printf("CPU OEM ID : %s (MP legacy fallback) /n", ptrmpConfigTable->oemId);
            ptrEntry = (char*) (mpFloatingPointStruct.tableConfig + sizeof(MpConfigTable) + 1);
            enumProcessorAndIoApic();
            return;
        }
    }
    if (x64.log) x64.log->printf("Cantidad de Procesadores Detectados: [0] (sin ACPI ni MP) /n");
}

AcpiRsdp* Smp::findRsdp() {
    for (u32 i = ACPI_RSDP_SEARCH_START; i < ACPI_RSDP_SEARCH_END; i += 16) {
        AcpiRsdp* r = (AcpiRsdp*) i;
        if (r->signature[0]=='R' && r->signature[1]=='S' && r->signature[2]=='D' &&
            r->signature[3]==' ' && r->signature[4]=='P' && r->signature[5]=='T' &&
            r->signature[6]=='R' && r->signature[7]==' ') {
            if (acpiChecksum(r, 20)) return r;
        }
    }
    return 0;
}

AcpiMadt* Smp::findMadt(AcpiSdtHeader* rsdt) {
    if (rsdt->signature[0]!='R' || rsdt->signature[1]!='S' ||
        rsdt->signature[2]!='D' || rsdt->signature[3]!='T') return 0;
    if (!acpiChecksum(rsdt, rsdt->length)) return 0;
    u32* entries = (u32*) ((char*) rsdt + sizeof(AcpiSdtHeader));
    u32 count = (rsdt->length - sizeof(AcpiSdtHeader)) / 4;
    for (u32 i = 0; i < count; i++) {
        u32 sdtPhys = entries[i];
        u32 sdtOffs = sdtPhys & 0xFFF;
        u8* base = kernelMemory->mapDeviceMemory(sdtPhys, sizeof(AcpiSdtHeader), "acpi.sdt");
        if (!base) continue;
        AcpiSdtHeader* sdt = (AcpiSdtHeader*) (base + sdtOffs);
        if (sdt->signature[0]=='A' && sdt->signature[1]=='P' &&
            sdt->signature[2]=='I' && sdt->signature[3]=='C') {
            if (sdt->length > (VM_PAGE_SIZE - sdtOffs)) {
                base = kernelMemory->mapDeviceMemory(sdtPhys, sdt->length, "acpi.madt");
                if (!base) continue;
                sdt = (AcpiSdtHeader*) (base + sdtOffs);
            }
            if (acpiChecksum(sdt, sdt->length)) return (AcpiMadt*) sdt;
        }
    }
    return 0;
}

void Smp::parseMadt(AcpiMadt* madt) {
    mpConfigTable.lapicAddress = madt->lapicAddress;
    char* start = (char*) madt + sizeof(AcpiMadt);
    char* end   = (char*) madt + madt->header.length;
    for (char* p = start; p < end; ) {
        AcpiMadtEntry* e = (AcpiMadtEntry*) p;
        if (e->length == 0) break;
        if (e->type == ACPI_MADT_TYPE_LAPIC) {
            AcpiMadtLapic* la = (AcpiMadtLapic*) e;
            if ((la->flags & 0x1) && countProcessors < 12) {
                EntryProcessor* ep = &entryProcessors[countProcessors];
                ep->type               = 0;
                ep->localApicId        = la->apicId;
                ep->localApicVersion   = 0;
                ep->flags              = 0x1 | (la->acpiProcessorId == 0 ? 0x2 : 0);
                ep->signature          = 0;
                ep->featureFlags       = 0;
                ep->reserved           = 0;
                if (la->acpiProcessorId == 0) {
                    BSProcessor = ep;
                    x64.cpu[0]->entryProcessor = ep;
                }
                countProcessors++;
            }
        } else if (e->type == ACPI_MADT_TYPE_IOAPIC) {
            AcpiMadtIoapic* io = (AcpiMadtIoapic*) e;
            if (countIoApic < 3) {
                EntryIoApic* iop = &entryIoApic[countIoApic];
                iop->type    = 2;
                iop->apicId  = io->ioApicId;
                iop->version = 0;
                iop->flags   = 0x1;
                iop->address = io->ioApicAddress;
                countIoApic++;
            }
        }
        p += e->length;
    }
    if (x64.log) x64.log->printf("Cantidad de Procesadores Detectados: [%i] /n", countProcessors);
    if (x64.log) x64.log->printf("Cantidad de IO APIC Detectados: [%i] /n", countIoApic);
}

bool Smp::initFromAcpi() {
    AcpiRsdp* rsdp = findRsdp();
    if (!rsdp) return false;
    if (x64.log) x64.log->printf("ACPI RSDP found rev=%i rsdt=%h /n",
                                  (int) rsdp->revision, (u32) rsdp->rsdtAddress);
    u32 rsdtPhys   = rsdp->rsdtAddress;
    u32 pageOffset = rsdtPhys & 0xFFF;
    u8* rsdtBase   = kernelMemory->mapDeviceMemory(rsdtPhys, sizeof(AcpiSdtHeader), "acpi.rsdt");
    if (!rsdtBase) {
        if (x64.log) x64.log->printf("ACPI: map RSDT header fail /n");
        return false;
    }
    AcpiSdtHeader* rsdt = (AcpiSdtHeader*) (rsdtBase + pageOffset);
    if (rsdt->length > (VM_PAGE_SIZE - pageOffset)) {
        rsdtBase = kernelMemory->mapDeviceMemory(rsdtPhys, rsdt->length, "acpi.rsdt");
        if (!rsdtBase) {
            if (x64.log) x64.log->printf("ACPI: map RSDT full fail /n");
            return false;
        }
        rsdt = (AcpiSdtHeader*) (rsdtBase + pageOffset);
    }
    AcpiMadt* madt = findMadt(rsdt);
    if (!madt) { if (x64.log) x64.log->printf("ACPI MADT not found /n"); return false; }
    if (x64.log) x64.log->printf("ACPI MADT found len=%i /n", (int) madt->header.length);
    parseMadt(madt);
    return countProcessors > 0;
}

bool Smp::acpiChecksum(void* ptr, u32 size) {
    u8 sum = 0;
    u8* p = (u8*) ptr;
    for (u32 i = 0; i < size; i++) sum += p[i];
    return sum == 0;
}

int Smp::getmpFloatingPointStruct() {
    for (u32 i = PTR_BIOS_EBDA; i < PTR_BIOS_END_EBDA; i += 16) {
        if (*(u32*) i == 0x5F504D5F) {
            if (checksum((char*) i, sizeof(MpFloatingPointStruct))) {
                kMemory.memcpy((char*) &mpFloatingPointStruct, (char*) i, sizeof(MpFloatingPointStruct));
                return 1;
            }
        }
    }
    return 0;
}

bool Smp::checksum(char *ptrTable, u32 size) {
    char sum = 0;
    for (u32 i = 0; i < size; i++) sum += ptrTable[i];
    return (sum == 0);
}

int Smp::enumProcessorAndIoApic() {
    char *auxPtrEntry = ptrEntry;
    for (int i = 0; i < mpConfigTable.entryCount; i++) {
        if (auxPtrEntry[0] == MP_ENTRY_PROC) {
            if (((EntryProcessor*) auxPtrEntry)->flags & 0x1) {
                kMemory.memcpy((char*) &entryProcessors[countProcessors], (char*) auxPtrEntry, sizeof(EntryProcessor));
                if (((EntryProcessor*) auxPtrEntry)->flags & 0x2) {
                    BSProcessor = &entryProcessors[countProcessors];
                    x64.cpu[0]->entryProcessor = &entryProcessors[countProcessors];
                }
                countProcessors++;
            }
            auxPtrEntry += sizeof(EntryProcessor);
        } else if (auxPtrEntry[0] == MP_ENTRY_IOAPIC) {
            if (((EntryIoApic*) auxPtrEntry)->flags & 0x1) {
                kMemory.memcpy((char*) &entryIoApic[countIoApic], (char*) auxPtrEntry, sizeof(EntryIoApic));
                countIoApic++;
            }
            auxPtrEntry += sizeof(EntryIoApic);
        } else
            auxPtrEntry += sizeof(EntryIoApic);
    }
    if (x64.log) x64.log->printf("Cantidad de Procesadores Detectados: [%i] /n", countProcessors);
    if (x64.log) x64.log->printf("Cantidad de IO APIC Detectados: [%i] /n", countIoApic);
    return 0;
}

int Smp::getcountIoApic()  { return countIoApic; }
int Smp::getcountProcessador() { return countProcessors; }

EntryIoApic* Smp::getIoPic(int index) {
    if (index > countIoApic) return &entryIoApic[0];
    return &entryIoApic[index];
}

EntryProcessor* Smp::getProcessador(int index) {
    if (index > countProcessors) return &entryProcessors[0];
    return &entryProcessors[index];
}
