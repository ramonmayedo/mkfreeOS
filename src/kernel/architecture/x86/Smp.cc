/*Copyright (C) 2019  Ramón Mayedo Morales (mkfreeos@gmail.com)

This program is free software: you can redistribute it and/or modify
it under the terms of the GNU General Public License as published by
the Free Software Foundation, either version 3 of the License, or
(at your option) any later version.

This program is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU General Public License for more details.

You should have received a copy of the GNU General Public License
along with this program.  If not, see <http://www.gnu.org/licenses/>
 */

#include "Smp.h"
#include "X86Components.h"
#include "../../libs/collections/KMemory.h"   //kMemory global
#include "../../core/memory/KernelMemoryManager.h"   //kernelMemory global — mapping ACPI

extern X86Components x86;

Smp::Smp() {
   
}

void Smp::initialized() {
    countIoApic = 0;
    countProcessors = 0;
    //Prioridad ACPI MADT — es el estándar moderno y refleja fielmente la
    //topología pasada por QEMU (-smp cpus=N). MP Table legacy la genera QEMU
    //como stub compat pero a veces solo con 1 procesador aunque el hipervisor
    //tenga N (observado bajo TCG con -smp cpus=2). MP legacy queda como
    //fallback para HW arcaico que no expone ACPI (raro hoy).
    if (initFromAcpi()) {
        if (x86.log) x86.log->printf("SMP via ACPI MADT /n");
        return;
    }
    if (getmpFloatingPointStruct()) {
        MpConfigTable *ptrmpConfigTable = (MpConfigTable*) mpFloatingPointStruct.tableConfig;
        if (ptrmpConfigTable->signature == 0x504D4350 && checksum((char*) ptrmpConfigTable, sizeof (ptrmpConfigTable->length)) == 0) {
            kMemory.memcpy((char*) &mpConfigTable, (char*) mpFloatingPointStruct.tableConfig, sizeof (MpConfigTable));
            if (x86.log) x86.log->printf("CPU OEM ID : %s (MP legacy fallback) /n", ptrmpConfigTable->oemId);
            ptrEntry = (char*) (mpFloatingPointStruct.tableConfig + sizeof (MpConfigTable) + 1);
            enumProcessorAndIoApic();
            return;
        }
    }
    //Ni ACPI ni MP legacy: sistema queda single-CPU (Scheduler::add clampa).
    if (x86.log) x86.log->printf("Cantidad de Procesadores Detectados: [0] (sin ACPI ni MP) /n");
}

//====== ACPI MADT fallback ==================================================

//Escanea el BIOS ROM area (16-byte aligned) buscando la firma "RSD PTR ".
//QEMU con seabios coloca el RSDP en este rango. Valida checksum de 20 bytes.
AcpiRsdp* Smp::findRsdp() {
    for (u32 i = ACPI_RSDP_SEARCH_START; i < ACPI_RSDP_SEARCH_END; i += 16) {
        AcpiRsdp* r = (AcpiRsdp*) i;
        if (r->signature[0] == 'R' && r->signature[1] == 'S' &&
            r->signature[2] == 'D' && r->signature[3] == ' ' &&
            r->signature[4] == 'P' && r->signature[5] == 'T' &&
            r->signature[6] == 'R' && r->signature[7] == ' ') {
            if (acpiChecksum(r, 20)) return r;
        }
    }
    return 0;
}

//RSDT contiene un array de u32 pointers a SDTs. Busca la que tenga signature
//"APIC" (MADT). Verifica checksum antes de retornar.
//`rsdt` viene ya mapeado por el caller (initFromAcpi). Cada SDT entry en RSDT
//es OTRA direccion fisica — se mapea aqui con offset intra-pagina preservado.
AcpiMadt* Smp::findMadt(AcpiSdtHeader* rsdt) {
    if (rsdt->signature[0]!='R' || rsdt->signature[1]!='S' ||
        rsdt->signature[2]!='D' || rsdt->signature[3]!='T') return 0;
    if (!acpiChecksum(rsdt, rsdt->length)) return 0;
    u32* entries = (u32*) ((char*) rsdt + sizeof(AcpiSdtHeader));
    u32 count = (rsdt->length - sizeof(AcpiSdtHeader)) / 4;
    for (u32 i = 0; i < count; i++) {
        u32 sdtPhys = entries[i];
        u32 sdtOffs = sdtPhys & 0xFFF;
        //Mapear header de este SDT (una pagina); virt del MMIO zone, page-aligned.
        u8* base = kernelMemory->mapDeviceMemory(sdtPhys, sizeof(AcpiSdtHeader), "acpi.sdt");
        if (!base) continue;
        AcpiSdtHeader* sdt = (AcpiSdtHeader*) (base + sdtOffs);
        if (sdt->signature[0]=='A' && sdt->signature[1]=='P' &&
            sdt->signature[2]=='I' && sdt->signature[3]=='C') {
            //Es MADT — extender mapeo si cruza pagina.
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

//Rellena entryProcessors[] (tipo 0) y entryIoApic[] (tipo 1) iterando las
//entries variable-length de MADT. Formato compatible con enumProcessorAndIoApic.
//BSP: convencion QEMU — acpiProcessorId == 0.
void Smp::parseMadt(AcpiMadt* madt) {
    mpConfigTable.lapicAddress = madt->lapicAddress;
    char* start = (char*) madt + sizeof(AcpiMadt);
    char* end   = (char*) madt + madt->header.length;
    for (char* p = start; p < end; ) {
        AcpiMadtEntry* e = (AcpiMadtEntry*) p;
        if (e->length == 0) break;   //defensa contra tabla corrupta
        if (e->type == ACPI_MADT_TYPE_LAPIC) {
            AcpiMadtLapic* la = (AcpiMadtLapic*) e;
            if ((la->flags & 0x1) && countProcessors < 12) {
                EntryProcessor* ep = &entryProcessors[countProcessors];
                ep->type = 0;
                ep->localApicId = la->apicId;
                ep->localApicVersion = 0;   //MADT no lo aporta
                ep->flags = 0x1 | (la->acpiProcessorId == 0 ? 0x2 : 0);
                ep->signature = 0;
                ep->featureFlags = 0;
                ep->reserved = 0;
                if (la->acpiProcessorId == 0) {
                    BSProcessor = ep;
                    x86.cpu[0]->entryProcessor = ep;
                }
                countProcessors++;
            }
        } else if (e->type == ACPI_MADT_TYPE_IOAPIC) {
            AcpiMadtIoapic* io = (AcpiMadtIoapic*) e;
            if (countIoApic < 3) {
                EntryIoApic* iop = &entryIoApic[countIoApic];
                iop->type = 2;
                iop->apicId = io->ioApicId;
                iop->version = 0;
                iop->flags = 0x1;
                iop->address = io->ioApicAddress;
                countIoApic++;
            }
        }
        p += e->length;
    }
    if (x86.log) x86.log->printf("Cantidad de Procesadores Detectados: [%i] /n", countProcessors);
    if (x86.log) x86.log->printf("Cantidad de IO APIC Detectados: [%i] /n", countIoApic);
}

bool Smp::initFromAcpi() {
    AcpiRsdp* rsdp = findRsdp();
    if (!rsdp) return false;
    if (x86.log) x86.log->printf("ACPI RSDP found rev=%i rsdt=%h /n",
                                 (int) rsdp->revision, (u32) rsdp->rsdtAddress);

    //RSDT vive en memoria fisica alta (fuera del identity map del kernel).
    //kernelMemory->mapDeviceMemory retorna un virtual page-aligned del MMIO
    //zone — NO identity. Debemos capturar el retorno y sumar el offset
    //dentro de la pagina fisica para obtener el puntero real al header.
    u32 rsdtPhys   = rsdp->rsdtAddress;
    u32 pageOffset = rsdtPhys & 0xFFF;
    u8* rsdtBase   = kernelMemory->mapDeviceMemory(rsdtPhys, sizeof(AcpiSdtHeader), "acpi.rsdt");
    if (!rsdtBase) {
        if (x86.log) x86.log->printf("ACPI: map RSDT header fail /n");
        return false;
    }
    AcpiSdtHeader* rsdt = (AcpiSdtHeader*) (rsdtBase + pageOffset);

    //Ahora que sabemos length, mapear el RSDT completo si cruza pagina.
    if (rsdt->length > (VM_PAGE_SIZE - pageOffset)) {
        rsdtBase = kernelMemory->mapDeviceMemory(rsdtPhys, rsdt->length, "acpi.rsdt");
        if (!rsdtBase) {
            if (x86.log) x86.log->printf("ACPI: map RSDT full fail /n");
            return false;
        }
        rsdt = (AcpiSdtHeader*) (rsdtBase + pageOffset);
    }

    AcpiMadt* madt = findMadt(rsdt);
    if (!madt) { if (x86.log) x86.log->printf("ACPI MADT not found /n"); return false; }
    if (x86.log) x86.log->printf("ACPI MADT found len=%i /n", (int) madt->header.length);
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
    for (u32 i = PTR_BIOS_EBDA; i < PTR_BIOS_END_EBDA; i += 16) { //Se revisa en la zona extendida del bios en busac de la entrada _MP_ alineada en 16
        if (*(u32*) i == 0x5F504D5F) { //Si se encuentra
            if (checksum((char*) i, sizeof (MpFloatingPointStruct))) { //Se realiza la suma de comprobacion
                kMemory.memcpy((char*) &mpFloatingPointStruct, (char*) i, sizeof (MpFloatingPointStruct));
                return 1;
            }
        }
    }
    return 0;
}

bool Smp::checksum(char *ptrTable, u32 size) {
    char sum = 0;
    for (int i = 0; i < size; i++)
        sum += ptrTable[i];
    return (sum == 0);
}

int Smp::enumProcessorAndIoApic() {
    char *auxPtrEntry = ptrEntry;
    for (int i = 0; i < mpConfigTable.entryCount; i++) {
        if (auxPtrEntry[0] == MP_ENTRY_PROC) {
            if (((EntryProcessor*) auxPtrEntry)->flags & 0x1) {
                kMemory.memcpy((char*) &entryProcessors[countProcessors], (char*) auxPtrEntry, sizeof (EntryProcessor));
                if (((EntryProcessor*) auxPtrEntry)->flags & 0x2){
                    BSProcessor = &entryProcessors[countProcessors];
                    x86.cpu[0]->entryProcessor = &entryProcessors[countProcessors];
                }                    
                countProcessors++; 
            }
            auxPtrEntry += sizeof (EntryProcessor);
        } else if (auxPtrEntry[0] == MP_ENTRY_IOAPIC) {
            if (((EntryIoApic*) auxPtrEntry)->flags & 0x1) {
                kMemory.memcpy((char*) &entryIoApic[countIoApic], (char*) auxPtrEntry, sizeof (EntryIoApic));
                countIoApic++;
            }
            auxPtrEntry += sizeof (EntryIoApic);
        } else
            auxPtrEntry += sizeof (EntryIoApic);
    }
    if (x86.log) x86.log->printf("Cantidad de Procesadores Detectados: [%i] /n", countProcessors);
    if (x86.log) x86.log->printf("Cantidad de IO APIC Detectados: [%i] /n", countIoApic);
    return 0;
}

int Smp::getcountIoApic() {
    return countIoApic;
}

int Smp::getcountProcessador() {
    return countProcessors;
}

 EntryIoApic * Smp::getIoPic(int index){
    if (index > countIoApic)
        return &entryIoApic[0];
    else
        return &entryIoApic[index];
}
 
EntryProcessor* Smp::getProcessador(int index) {
    if (index > countProcessors)
        return &entryProcessors[0];
    else
        return &entryProcessors[index];
}
