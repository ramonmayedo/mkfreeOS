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

#include "IntHandler.h"
#include "../intel/IrqVectors.h"
#include "X86Components.h"

extern X86Components x86;

//Mapper vector físico x86 → IrqLine neutral. Usado por dispatch().
static IrqLine lineOfVector(int v) {
    switch (v) {
        case X86_IRQ_PIT_TIMER:  return IRQ_PIT_TIMER;
        case X86_IRQ_KEYBOARD:   return IRQ_KEYBOARD;
        case X86_IRQ_MOUSE:      return IRQ_MOUSE;
        case X86_IRQ_DISK_0:     return IRQ_DISK_0;
        case X86_IRQ_DISK_1:     return IRQ_DISK_1;
        case X86_IRQ_FPU_ERROR:  return IRQ_FPU_ERROR;
        case X86_IRQ_APIC_TIMER: return IRQ_APIC_TIMER;
        default:                 return IRQ_COUNT;   //sentinel = no match
    }
}

IntHandler::IntHandler() {
}

int IntHandler::enabledInterrupt(u8 index, u32 handler) {
    if (controllerMode == ControllerIoApic)
        ioapic.enabledInterrupt(index, handler);
    return 0;
}

void IntHandler::eoi() {
    if (controllerMode == ControllerPic8259)
        pic8259.eoi();
    else if (controllerMode == ControllerIoApic)
        lapic.eoi();
}

void IntHandler::initialized() {
    x86.modeProtected.initIdt();
    pic8259.initialize();
    controllerMode = ControllerPic8259;
    if (x86.cpu.getcpuFeaturesEDX().APIC) { //Si soporta APIC se cambia de manera automatica
        pic8259.diseabled();
        lapic.initialized();
        ioapic.initialized(0xFEC00000);
        controllerMode = ControllerIoApic;
    }
    asm("sti");
}

bool IntHandler::initializedCPUs(Cpus *cpu) {
    return lapic.initializedCPUs(cpu);
}

int IntHandler::getLapicId() {
    return lapic.getLapicId();
}

void IntHandler::initializeApLapic() {
    lapic.initializeAp();
}

void IntHandler::sendReschedIpi(u32 targetLapicId) {
    lapic.sendIpi(targetLapicId, X86_IRQ_RESCHED_IPI);
}

//IArchInterrupt — delegación 1-línea al legacy (evita duplicar lógica)
void IntHandler::initialize()             { initialized(); }
void IntHandler::enable()                 { asm volatile("sti"); }
void IntHandler::disable()                { asm volatile("cli"); }
void IntHandler::endOfInterrupt(IrqLine)  { eoi(); }

//Save/restore de IF via EFLAGS. AT&T syntax: pushfl/popfl (32-bit).
InterruptState IntHandler::saveDisable() {
    u32 eflags;
    asm volatile("pushfl; popl %0; cli" : "=r"(eflags) :: "memory");
    return { eflags };
}
void IntHandler::restore(InterruptState state) {
    asm volatile("pushl %0; popfl" :: "r"(state.raw) : "memory", "cc");
}

void IntHandler::registerHandler(IrqLine irq, void (*fn)(void *ctx, IrqLine irq), void *ctx) {
    if (irq >= 0 && irq < IRQ_COUNT) { handlers[irq].fn = fn; handlers[irq].ctx = ctx; }
}

void IntHandler::dispatch(int vector) {
    IrqLine line = lineOfVector(vector);
    if (line < IRQ_COUNT && handlers[line].fn)
        handlers[line].fn(handlers[line].ctx, line);
}
