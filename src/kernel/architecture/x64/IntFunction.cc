#include "IntFunction.h"
#include "X64Components.h"
#include "../intel/IrqVectors.h"
#include "../arch.h"
#include "../../core/score.h"

extern X64Components x64;
extern Arch          arch;
extern KernelCore    core;
extern int           x64KernelDelay;

void c_passint() {
    x64.intHandler.eoi();
}

void c_int_timer() {
    x64.intHandler.eoi();
    if (x64KernelDelay > 0) x64KernelDelay--;
    x64.intHandler.dispatch(X86_IRQ_PIT_TIMER);
}

void c_lapic_timer() {
    x64.intHandler.eoi();
    if (x64KernelDelay > 0) x64KernelDelay--;
    x64.intHandler.dispatch(X86_IRQ_APIC_TIMER);
}

//IPI de reschedule: EOI + retorno al scheduler. El IRETQ en star.asm despierta
//el hlt del idle loop y pickNext() re-corre naturalmente.
void c_ipi_reschedule() {
    x64.intHandler.eoi();
}

void c_int_keyboard() {
    x64.intHandler.dispatch(X86_IRQ_KEYBOARD);
    x64.intHandler.eoi();
}

void c_int_disk0() { x64.intHandler.dispatch(X86_IRQ_DISK_0); }
void c_int_disk1() { x64.intHandler.dispatch(X86_IRQ_DISK_1); }

void c_mouse_ps2() {
    x64.intHandler.dispatch(X86_IRQ_MOUSE);
    x64.intHandler.eoi();
}

void c_gp() {
    arch.eventHandler->onException(EX_GENERAL_PROTECTION, 0);
}

//Page fault en x64. Error code y RIP del frame de CPU via rbp.
//Stack desde rbp: [0]=old_rbp, [1]=retaddr, [2..16]=SAVE_REGS (rax..r15),
//[17]=error_code (CPU), [18]=RIP, [19]=CS, [20]=RFLAGS, [21]=RSP, [22]=SS.
void c_page_fault() {
    u64 addr;
    u64 *rbpVal;
    asm volatile("movq %%cr2,%0"  : "=r"(addr));
    asm volatile("movq %%rbp, %0" : "=m"(rbpVal));
    u64 errorCode = rbpVal[17];
    u64 faultRip  = rbpVal[18];
    arch.eventHandler->onPageFault((void*)(uptr)addr, (u32)errorCode, (u32)faultRip);
}

//Syscall via int 0x80 (TRAPGATE). Parametros en registros x64 (misma convencion
//que x86 para compatibilidad: AX=no, CX=p1, DX=p2, BX=p3, SI=p4, DI=p5).
//El ret value se almacena en el slot de rax del frame SAVE_REGS (rbpVal[2]).
void c_syscall() {
    u64 noSyscall, p1, p2, p3, p4, p5, ret;
    u64 *rbpVal;
    asm volatile("movq %%rax,%0" : "=m"(noSyscall));
    asm volatile("movq %%rcx,%0" : "=m"(p1));
    asm volatile("movq %%rdx,%0" : "=m"(p2));
    asm volatile("movq %%rbx,%0" : "=m"(p3));
    asm volatile("movq %%rsi,%0" : "=m"(p4));
    asm volatile("movq %%rdi,%0" : "=m"(p5));
    asm volatile("movq %%rbp, %0" : "=m"(rbpVal));
    arch.eventHandler->saveCurrentContext(rbpVal);
    ret = (u64) arch.eventHandler->onSyscall((u32)noSyscall,(u32)p1,(u32)p2,(u32)p3,(u32)p4,(u32)p5);
    rbpVal[2] = ret;   //parchea rax guardado en el frame SAVE_REGS
}

void c_bootCpus() {
    if (x64.log) x64.log->printf("CPU %i running /n", x64.intHandler.getLapicId());
    x64.modeProtected.loadIdt();
    x64.intHandler.initializeApLapic();
    core.schedulerService.schedule();
    while (1) asm volatile("sti; hlt; cli");
}
