#include "IntHandler.h"
#include "../intel/IrqVectors.h"
#include "X64Components.h"

extern X64Components x64;

static IrqLine lineOfVector(int v) {
    switch (v) {
        case X86_IRQ_PIT_TIMER:  return IRQ_PIT_TIMER;
        case X86_IRQ_KEYBOARD:   return IRQ_KEYBOARD;
        case X86_IRQ_MOUSE:      return IRQ_MOUSE;
        case X86_IRQ_DISK_0:     return IRQ_DISK_0;
        case X86_IRQ_DISK_1:     return IRQ_DISK_1;
        case X86_IRQ_FPU_ERROR:  return IRQ_FPU_ERROR;
        case X86_IRQ_APIC_TIMER: return IRQ_APIC_TIMER;
        default:                 return IRQ_COUNT;
    }
}

IntHandler::IntHandler() {}

int IntHandler::enabledInterrupt(u8 index, u64 handler) {
    if (controllerMode == ControllerIoApic)
        ioapic.enabledInterrupt(index, (u32) handler);
    return 0;
}

void IntHandler::eoi() {
    if (controllerMode == ControllerPic8259)
        pic8259.eoi();
    else if (controllerMode == ControllerIoApic)
        lapic.eoi();
}

void IntHandler::initialized() {
    x64.modeProtected.initIdt();
    pic8259.initialize();
    controllerMode = ControllerPic8259;
    if (x64.cpu.getcpuFeaturesEDX().APIC) {
        pic8259.diseabled();
        lapic.initialized();
        ioapic.initialized(0xFEC00000);
        controllerMode = ControllerIoApic;
    }
    asm volatile("sti");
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

void IntHandler::initialize()             { initialized(); }
void IntHandler::enable()                 { asm volatile("sti"); }
void IntHandler::disable()                { asm volatile("cli"); }
void IntHandler::endOfInterrupt(IrqLine)  { eoi(); }

//Save/restore de IF via RFLAGS (64-bit pushfq/popfq).
//El IF esta en el bit 9, dentro de los primeros 32 bits — u32 raw es suficiente.
InterruptState IntHandler::saveDisable() {
    u64 rflags;
    asm volatile("pushfq; popq %0; cli" : "=r"(rflags) :: "memory");
    return { (u32)(rflags & 0xFFFFFFFF) };
}
void IntHandler::restore(InterruptState state) {
    u64 flags = state.raw;
    asm volatile("pushq %0; popfq" :: "r"(flags) : "memory", "cc");
}

void IntHandler::registerHandler(IrqLine irq, void (*fn)(void *ctx, IrqLine irq), void *ctx) {
    if (irq >= 0 && irq < IRQ_COUNT) { handlers[irq].fn = fn; handlers[irq].ctx = ctx; }
}

void IntHandler::dispatch(int vector) {
    IrqLine line = lineOfVector(vector);
    if (line < IRQ_COUNT && handlers[line].fn)
        handlers[line].fn(handlers[line].ctx, line);
}
