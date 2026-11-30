#include "Lapic.h"
#include "../intel/includes/ApicTypes.h"
#include "../intel/IrqVectors.h"
#include "X64Components.h"
#include "../../core/memory/VirtualMemory.h"
#include "../../libs/collections/KMemory.h"
#include "includes/VirtualMemoryTypes.h"

extern X64Components x64;
extern u64 asm_bootCPUs;
extern "C" void c_bootCpus();
extern int x64KernelDelay;

Lapic::Lapic() {}

int Lapic::initialized() {
    apicMemoryBase = (u8*) getapicMemoryBase();
    virtualMemory->map(nullptr, (u8*) apicMemoryBase, (u8*) apicMemoryBase, WM_PG_CACHE_DISABLED);
    writeApic(REG_LAPIC_VIR, 0x20 + IRQ_APIC_SPURIOUS | ENABLE);
    initTimer(TICKS_PER_SECOND);
    writeApic(REG_LAPIC_LINT0, 0x00010000);
    writeApic(REG_LAPIC_LINT1, 0x00010000);
    if (((readApic(REG_LAPIC_VER) >> 16) & 0xFF) >= 4)
        writeApic(REG_LAPIC_CLVT, 0x00010000);

    writeApic(REG_LAPIC_ELVT, IRQ_APIC_SPURIOUS + 1);
    writeApic(REG_LAPIC_ESR, 0);
    writeApic(REG_LAPIC_ESR, 0);
    writeApic(REG_LAPIC_EOI, 0);
    writeApic(REG_LAPIC_ICRH, 0);

    writeApic(REG_LAPIC_ICRL, BCAST | INIT | LEVEL);
    while (readApic(REG_LAPIC_ICRL) & DELIVS)
        writeApic(REG_LAPIC_TPR, 0);

    if (x64.log) x64.log->printf("LAPIC Inicializado.... /n");
    writeApic(REG_LAPIC_EOI, 0);
    return 0;
}

void Lapic::initializeAp() {
    writeApic(REG_LAPIC_VIR, 0x20 + IRQ_APIC_SPURIOUS | ENABLE);
    writeApic(REG_LAPIC_LINT0, 0x00010000);
    writeApic(REG_LAPIC_LINT1, 0x00010000);
    if (((readApic(REG_LAPIC_VER) >> 16) & 0xFF) >= 4)
        writeApic(REG_LAPIC_CLVT, 0x00010000);
    writeApic(REG_LAPIC_ELVT, IRQ_APIC_SPURIOUS + 1);
    writeApic(REG_LAPIC_ESR, 0);
    writeApic(REG_LAPIC_ESR, 0);
    writeApic(REG_LAPIC_EOI, 0);
    writeApic(REG_LAPIC_TPR, 0);
    initTimer(TICKS_PER_SECOND);
    if (x64.log) x64.log->printf("LAPIC AP ready cpu=%i /n", getLapicId());
}

u32 Lapic::getapicMemoryBase() {
    u32 low, high;
    x64.cpu.readMSR(low, high, APIC_BASE_MSR);
    return (low & 0xfffff000);
}

void Lapic::setapicMemoryBase(u32 base) {
    u32 high = 0;
    x64.cpu.writeMSR(base, high, APIC_BASE_MSR);
}

u32 Lapic::readApic(u32 index) {
    return *(volatile u32*)&(apicMemoryBase[index]);
}

void Lapic::writeApic(u32 index, u32 value) {
    *(volatile u32*)&apicMemoryBase[index] = value;
}

int Lapic::getLapicId() {
    return readApic(ID) >> 24;
}

void Lapic::eoi() {
    writeApic(REG_LAPIC_EOI, 0);
}

void Lapic::sendIpi(u32 targetLapicId, u8 vector) {
    writeApic(REG_LAPIC_ICRH, targetLapicId << 24);
    writeApic(REG_LAPIC_ICRL, ((u32) vector) | FIXED | ASSERT);
    while (readApic(REG_LAPIC_ICRL) & DELIVS) {}
}

bool Lapic::initializedCPUs(Cpus *cpu) {
    kMemory.memcpy((char*) 0x1000, (char*) &asm_bootCPUs, 512);
    PtrBootCpusData64 *ptr = (PtrBootCpusData64*) (0x1000 + 492);
    ptr->gdtrLimit   = cpu->gdtr.limit;
    ptr->gdtrBase    = (u32) cpu->gdtr.base;   //base del kernel < 4GB
    ptr->pad         = 0;
    ptr->stackCpu    = cpu->kstack;
    ptr->pml4Phys    = X64_PML4;
    ptr->pad2        = 0;
    ptr->bootCpusCode = (u64)(uptr) c_bootCpus;
    ptr->magic       = 0x0;
    u32 cpuId = cpu->entryProcessor->localApicId;

    x64.port.outb(CMOS_PORT, 0xF);
    x64.port.outb(CMOS_PORT + 1, 0x0A);

    writeApic(REG_LAPIC_ICRH, cpuId << 24);
    writeApic(REG_LAPIC_ICRL, INIT | LEVEL | ASSERT);
    delayus(10);
    writeApic(REG_LAPIC_ICRL, INIT | LEVEL);

    delayus(10000);
    for (int i = 0; i < 2; i++) {
        writeApic(REG_LAPIC_ICRH, cpuId << 24);
        writeApic(REG_LAPIC_ICRL, STARTUP | (0x1000 >> 12));
        delayus(200);
    }

    x64KernelDelay = 2;
    while (ptr->magic != 0x0507 && x64KernelDelay);

    if (ptr->magic == 0x0507) return true;

    if (x64.log) x64.log->printf("CPU %i NO inizializada... /n", cpuId);
    return false;
}

void Lapic::delayus(u32 delay) {
    for (u32 i = 0; i < delay; i++)
        x64.port.inb(0x80);
}

void Lapic::initTimer(u32 hz) {
    writeApic(REG_LAPIC_DRC, LAPIC_DIV_16);
    writeApic(REG_LAPIC_LVT, LAPIC_TIMER_MASKED);
    writeApic(REG_LAPIC_RRI, 0xFFFFFFFF);

    x64.port.outb(0x43, 0x00);
    u8 pit_lo = x64.port.inb(0x40);
    u8 pit_hi = x64.port.inb(0x40);
    u16 pit_last = (u16)((pit_hi << 8) | pit_lo);
    u32 pit_elapsed = 0;
    u32 pit_safety = 0;
    while (pit_elapsed < 11932) {
        x64.port.outb(0x43, 0x00);
        pit_lo = x64.port.inb(0x40);
        pit_hi = x64.port.inb(0x40);
        u16 pit_now = (u16)((pit_hi << 8) | pit_lo);
        u32 pit_diff;
        if (pit_now <= pit_last) pit_diff = pit_last - pit_now;
        else pit_diff = pit_last + (1193 - pit_now);
        pit_elapsed += pit_diff;
        pit_last = pit_now;
        if (++pit_safety > 1000000) break;
    }

    u32 lapic_remaining = readApic(REG_LAPIC_RRA);
    u32 lapic_ticks_per_sec = (0xFFFFFFFF - lapic_remaining) * 100;
    u32 initialCount = lapic_ticks_per_sec / hz;
    if (initialCount < 10000 || initialCount > 100000000) initialCount = 100000;

    writeApic(REG_LAPIC_DRC, LAPIC_DIV_16);
    writeApic(REG_LAPIC_LVT, LAPIC_TIMER_PERIODIC | X86_IRQ_APIC_TIMER);
    writeApic(REG_LAPIC_RRI, initialCount);
    if (x64.log) x64.log->printf("LAPIC calib: bus_hz=%i count=%i /n", lapic_ticks_per_sec, initialCount);
}
