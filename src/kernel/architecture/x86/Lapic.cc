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

#include "Lapic.h"
#include "../intel/includes/ApicTypes.h"
#include "../intel/IrqVectors.h"
#include "X86Components.h"
#include "../../core/memory/VirtualMemory.h" //virtualMemory* global
#include "../../libs/collections/KMemory.h"  //kMemory global

extern X86Components x86;
extern u32 asm_interrupt_apic_spurious;
extern u32 asm_bootCPUs;
extern u32 c_bootCpus;

Lapic::Lapic() {

}

int Lapic::initialized() {
    apicMemoryBase = (u8*) getapicMemoryBase();
    virtualMemory->map(nullptr, (u8*) apicMemoryBase, (u8*) apicMemoryBase, WM_PG_CACHE_DISABLED);
    x86.modeProtected.addHandlerInterrupt((IRQ_APIC_SPURIOUS), asm_interrupt_apic_spurious);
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
    
    if (x86.log) x86.log->printf("LAPIC Inicializado.... /n");
    writeApic(REG_LAPIC_EOI, 0);
    return 0;
}

//Fase 3a-2b: init del LAPIC local del AP. La MMIO base ya fue mapeada por el
//BSP (paginacion compartida), pero cada CPU fisico tiene SU propio LAPIC:
//los writes viajan al APIC local via hardware routing (misma direccion).
//Lo que hace este metodo:
//  - SVR con bit ENABLE  → habilita el LAPIC local (arranca deshabilitado)
//  - LINT0/LINT1 masked  → no procesamos NMI/8259 legacy en APs
//  - TPR=0               → aceptar cualquier prioridad de IRQ
//  - EOI + ESR clear     → estado limpio
//  - initTimer(...)      → arranca el timer LOCAL del AP (RRI del LAPIC local)
//Lo que NO hace: mapping virtual (compartido), registrar handler spurious
//(IDT global ya lo tiene), BCAST INIT (esa fue la sesion de bring-up).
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
    if (x86.log) x86.log->printf("LAPIC AP ready cpu=%i /n", getLapicId());
}

u32 Lapic::getapicMemoryBase() {
    u32 low, hight;
    x86.cpu.readMSR(low, hight, APIC_BASE_MSR);
    return (low & 0xfffff000);
}

void Lapic::setapicMemoryBase(u32 base) {
    u32 hight = 0;
    u32 low = base;
    x86.cpu.writeMSR(low, hight, APIC_BASE_MSR);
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

//Envia un IPI Fixed a un LAPIC ID especifico. Formato ICR-L:
//  bits 0-7 = vector; delivery mode = 000b (Fixed); dest mode = 0 (Physical);
//  level = 1 (Assert = 0x4000); trigger mode = 0 (Edge).
//Usado por Scheduler para forzar wake del target CPU (rompe hlt del idle loop
//y provoca pickNext del ready remoto que acaba de recibir un thread nuevo).
void Lapic::sendIpi(u32 targetLapicId, u8 vector) {
    writeApic(REG_LAPIC_ICRH, targetLapicId << 24);
    writeApic(REG_LAPIC_ICRL, ((u32) vector) | FIXED | ASSERT);
    while (readApic(REG_LAPIC_ICRL) & DELIVS) {}
}

bool Lapic::initializedCPUs(Cpus *cpu) {
    kMemory.memcpy((char*) 0x1000, (char*) &asm_bootCPUs, 512); //Codigo de trampolin para la cpu
    PtrBootCpusData *ptrBootCpus = (PtrBootCpusData*) (0x1000 + 492);
    ptrBootCpus->bootCpusCode = (u32) & c_bootCpus; //Codigo de salto al kernel
    ptrBootCpus->bootCPUmagicNumber = 0x0; //Numero magico CPU inicializada
    ptrBootCpus->kgdt = cpu->gdtr; //Tabla de descriptores globales
    ptrBootCpus->directoryPages = VM_KERNEL_PAGE_DIR; //Directorio de paginas
    ptrBootCpus->stackCpu = cpu->kstack; //Pila pila para esta CPU
    u32 cpuId = cpu->entryProcessor->localApicId;

    x86.port.outb(CMOS_PORT, 0xF);
    x86.port.outb(CMOS_PORT + 1, 0x0A);
    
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

    x86KernelDelay = 2; //2 ms en espera de que inicie (arch-interno, decrementado por timer IRQ)
    while (ptrBootCpus->bootCPUmagicNumber != 0x0507 && x86KernelDelay);

    if (ptrBootCpus->bootCPUmagicNumber == 0x0507)
        return true;

    if (x86.log) x86.log->printf("CPU %i NO inizializada... /n", cpuId);
    return false;
}

void Lapic::delayus(u32 delay) {
    for (int i = 0; i < delay; i++)
        x86.port.inb(0x80);
}

//Arranca el LAPIC timer en modo periodico. La calibracion via PIT es no
//determinista bajo WHPX (cada I/O port es un VM exit y el emulador puede
//devolver counter stale). Por ahora usamos un initialCount fijo que produce
//aprox 1000Hz en CPUs modernos post-2010 con divide 16.
//Si se cambia de host y el rate esta mal, ajustar LAPIC_INITIAL_COUNT.
//El parametro hz se ignora hasta que tengamos calibracion basada en TSC.
//Calibra el LAPIC timer usando el PIT como reloj de referencia y lo arranca
//en modo periodico a la frecuencia hz.
//PIT ya esta programado por Pit8253::initialize (freq base 1193182 Hz).
//Estrategia:
//  1) Arrancar LAPIC con count max, LVT enmascarado (para calibrar)
//  2) Polling del PIT counter para medir 10ms exactos
//  3) Leer LAPIC current count -> derivar bus freq
//  4) Configurar en orden Intel-correcto: DIVIDE -> LVT final -> INITIAL COUNT
void Lapic::initTimer(u32 hz) {
    //--- Calibracion ---
    writeApic(REG_LAPIC_DRC, LAPIC_DIV_16);
    writeApic(REG_LAPIC_LVT, LAPIC_TIMER_MASKED);
    writeApic(REG_LAPIC_RRI, 0xFFFFFFFF);   //arranca el timer con count max

    //Polling PIT counter, esperar 11932 ciclos = ~10ms a 1193182 Hz
    x86.port.outb(0x43, 0x00);
    u8 pit_lo = x86.port.inb(0x40);
    u8 pit_hi = x86.port.inb(0x40);
    u16 pit_last = (u16)((pit_hi << 8) | pit_lo);
    u32 pit_elapsed = 0;
    u32 pit_safety = 0;
    while (pit_elapsed < 11932) {
        x86.port.outb(0x43, 0x00);
        pit_lo = x86.port.inb(0x40);
        pit_hi = x86.port.inb(0x40);
        u16 pit_now = (u16)((pit_hi << 8) | pit_lo);
        u32 pit_diff;
        if (pit_now <= pit_last) pit_diff = pit_last - pit_now;
        else pit_diff = pit_last + (1193 - pit_now);
        pit_elapsed += pit_diff;
        pit_last = pit_now;
        if (++pit_safety > 1000000) break;   //safety corto (~1s worst case bajo WHPX)
    }

    //Cuantos ticks del LAPIC pasaron en 10ms -> extrapolar a 1s
    u32 lapic_remaining = readApic(REG_LAPIC_RRA);
    u32 lapic_ticks_per_sec = (0xFFFFFFFF - lapic_remaining) * 100;
    u32 initialCount = lapic_ticks_per_sec / hz;
    //Safety: si la calibracion salio con un count muy bajo (< 10000), la medicion
    //fallo (probablemente el PIT no cuenta bien en el emulador). Fallback a 100000
    //para evitar IRQ storm que congela emuladores interpretativos como Bochs.
    if (initialCount < 10000 || initialCount > 100000000) initialCount = 100000;

    //--- Config final del timer (orden Intel-correcto) ---
    writeApic(REG_LAPIC_DRC, LAPIC_DIV_16);
    writeApic(REG_LAPIC_LVT, LAPIC_TIMER_PERIODIC | X86_IRQ_APIC_TIMER);
    writeApic(REG_LAPIC_RRI, initialCount);
    if (x86.log) x86.log->printf("LAPIC calib: bus_hz=%i count=%i /n", lapic_ticks_per_sec, initialCount);
}