#include "X64Cpu.h"
#include "X64Components.h"
#include "X64ThreadContext.h"
#include "IntFunction.h"

extern X64Components x64;

void X64Cpu::idle() {
    asm volatile("sti; hlt; cli");
}

//Actualiza rsp0 del TSS del CPU actual. Cada context switch llama esto para
//que el proximo IRQ/syscall use la kernel stack del next thread.
void X64Cpu::setKernelStack(u64 stack) {
    u32 me = currentCpuId();
    x64.cpu[me]->tss.rsp0 = stack;
}

void X64Cpu::switchContext(u64* oldStack, u64 newStack) {
    switch_context(oldStack, newStack);
}

IArchThreadContext* X64Cpu::createUserContext(u64 entry, u64 stack) {
    return new X64ThreadContext(entry, stack);
}

IArchThreadContext* X64Cpu::createKernelContext(u64 entry, u64 arg) {
    return new X64ThreadContext(entry, arg, /*isKernelTask=*/true);
}

void X64Cpu::reset()    { x64.architecture.reset(); }
void X64Cpu::shutDown() { x64.architecture.shutDown(); }

void X64Cpu::initialize()      { x64.cpu.initialized(); }
void X64Cpu::initializeTimer() { x64.pit8253.initialize(); }
void X64Cpu::initializeSMP()   { x64.cpu.smp.initialized(); }
void X64Cpu::initializeCPUs()  { x64.cpu.initializedCpus(); }
const char* X64Cpu::getVendor(){ return (const char*) x64.cpu.getcpuVendor(); }
ICpuDevice* X64Cpu::getDevice(){ return &x64.cpu.cpuDevice; }

//Carga el TSS del BSP (selector 0x28) para habilitar el cambio automatico
//de pila en interrupciones desde ring 3. El hardware lo marcara busy.
void X64Cpu::startKernel() {
    asm volatile("movw $0x28, %%ax; ltr %%ax" : : : "ax");
}

u32 X64Cpu::backtrace(BacktraceFrame* out, u32 maxDepth) {
    u64 rbp;
    asm volatile("movq %%rbp, %0" : "=r"(rbp));
    u32 n = 0;
    for (; n < maxDepth; n++) {
        if (rbp < 0x100000 || rbp > 0x100000000ULL) break;
        u64* frame = (u64*) rbp;
        out[n].ebp = (u32) rbp;
        out[n].eip = (u32) frame[1];
        u64 nextRbp = frame[0];
        if (nextRbp <= rbp) break;
        rbp = nextRbp;
    }
    return n;
}

u32 X64Cpu::currentCpuId() {
    return (u32) x64.intHandler.getLapicId();
}

u32 X64Cpu::cpuCount() {
    int detected = x64.cpu.smp.getcountProcessador();
    return detected > 0 ? (u32) detected : 1;
}

void X64Cpu::sendReschedIpi(u32 targetCpuId) {
    x64.intHandler.sendReschedIpi(targetCpuId);
}
