#include "X86Cpu.h"
#include "X86Components.h"
#include "X86ThreadContext.h"
#include "IntFunction.h"   //extern "C" switch_context

extern X86Components x86;

//sti + hlt + cli: espera un IRQ manteniendo interrupts deshabilitadas al
//retornar (para leer estado del scheduler atomicamente).
void X86Cpu::idle() {
    asm volatile("sti; hlt; cli");
}

//Actualiza el ESP0 del TSS del CPU actual. Se llama en cada context switch
//para que el proximo syscall/IRQ use la kernel stack del next thread.
//Fase 3a-2a: usa el TSS del CPU actual, no el hardcoded [0]. En single-CPU
//currentCpuId()=0 → mismo comportamiento; en SMP cada AP escribe su TSS.
void X86Cpu::setKernelStack(u64 stack) {
    u32 me = currentCpuId();
    x86.cpu[me]->tss.esp0 = (u32) stack;
}

//Wrapper thin sobre el asm de star.asm. Castea u64→u32 internamente;
//x86 solo usa 32 bits de stack pointer.
void X86Cpu::switchContext(u64* oldStack, u64 newStack) {
    switch_context((u32*) oldStack, (u32) newStack);
}

//Factory de contexto arch-especifico per-thread. El ownership pasa al
//caller (Process::addThread → new Thread(ctx, ...) → context field).
IArchThreadContext* X86Cpu::createUserContext(u64 entry, u64 stack) {
    return new X86ThreadContext((u32) entry, (u32) stack);
}

//Kernel task: thread residente en anillo 0. `arg` viaja via cdecl al fn.
IArchThreadContext* X86Cpu::createKernelContext(u64 entry, u64 arg) {
    return new X86ThreadContext((u32) entry, (u32) arg, /*isKernelTask=*/true);
}

void X86Cpu::reset()    { x86.architecture.reset(); }
void X86Cpu::shutDown() { x86.architecture.shutDown(); }

void X86Cpu::initialize()       { x86.cpu.initialized(); }
void X86Cpu::initializeTimer()  { x86.pit8253.initialize(); }
void X86Cpu::initializeSMP()    { x86.cpu.smp.initialized(); }
void X86Cpu::initializeCPUs()   { x86.cpu.initializedCpus(); }
const char* X86Cpu::getVendor() { return (const char*) x86.cpu.getcpuVendor(); }
ICpuDevice* X86Cpu::getDevice() { return &x86.cpu.cpuDevice; }
void X86Cpu::startKernel() {
    x86.cpu[0]->kgdt[7].dacces = 0xE9;
    asm("movw $0x38, %ax; ltr %ax");
}

u32 X86Cpu::backtrace(BacktraceFrame* out, u32 maxDepth) {
    u32 ebp;
    asm volatile("mov %%ebp, %0" : "=r"(ebp));
    u32 n = 0;
    for (; n < maxDepth; n++) {
        if (ebp < 0x00100000 || ebp > 0x40000000) break;
        u32* frame = (u32*) ebp;
        out[n].ebp = ebp;
        out[n].eip = frame[1];
        u32 nextEbp = frame[0];
        if (nextEbp <= ebp) break;
        ebp = nextEbp;
    }
    return n;
}

//---- Fase 1 SMP-first: identidad de CPU -------------------------------------

//LAPIC ID del CPU actual. Antes de que initializeSMP corra, el intHandler
//puede no tener el LAPIC mapeado — retornamos 0 defensivamente en ese caso.
u32 X86Cpu::currentCpuId() {
    //x86.intHandler.getLapicId() lee REG_LAPIC ID>>24. Safe post-LAPIC-init.
    //En el path de single-CPU actual, el BSP es LAPIC ID 0 casi siempre.
    return (u32) x86.intHandler.getLapicId();
}

//Fase 3a-1: retorna el conteo real detectado por Smp. Los APs estan vivos
//en idle-hlt (c_bootCpus), pero aun no corren threads (Fase 3a-2). PerCpu<T>
//ya se dimensiona correctamente para todos los cores.
u32 X86Cpu::cpuCount() {
    int detected = x86.cpu.smp.getcountProcessador();
    return detected > 0 ? (u32) detected : 1;
}

//Fase 3a-3: dispara IPI al target CPU (x86: targetCpuId == LAPIC ID).
//Delega en IntHandler::sendReschedIpi -> Lapic::sendIpi con vector
//X86_IRQ_RESCHED_IPI (0x41).
void X86Cpu::sendReschedIpi(u32 targetCpuId) {
    x86.intHandler.sendReschedIpi(targetCpuId);
}
