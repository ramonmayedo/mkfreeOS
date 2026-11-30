#include "X64ThreadContext.h"
#include "../../core/score.h"
extern KernelCore core;

extern "C" void thread_start_asm();
extern "C" void kernel_thread_exit();

//Thread usuario: iretq CPL0 → CPL3 popa los 5 qwords del frame (RIP,CS,RFLAGS,RSP,SS).
X64ThreadContext::X64ThreadContext(u64 entry, u64 stack) {
    regs.rax = 0; regs.rbx = 0; regs.rcx = 0; regs.rdx = 0;
    regs.rsi = 0; regs.rdi = 0; regs.rbp = 0;
    regs.r8  = 0; regs.r9  = 0; regs.r10 = 0; regs.r11 = 0;
    regs.r12 = 0; regs.r13 = 0; regs.r14 = 0; regs.r15 = 0;
    regs.rip    = entry;
    regs.cs     = 0x20 | 3;   //uCS, DPL=3
    regs.ss     = 0x18 | 3;   //uDS, DPL=3
    regs.rsp    = stack;
    regs.rflags = 0x202;
}

//Kernel task: iretq CPL0 → CPL0. arg en rdi (SysV ABI primer argumento).
//La pila del thread apunta a &kernel_thread_exit como ret addr de fn.
X64ThreadContext::X64ThreadContext(u64 entry, u64 arg, bool /*isKernelTask*/) {
    regs.rax = 0; regs.rbx = 0; regs.rcx = 0; regs.rdx = 0;
    regs.rsi = 0; regs.rdi = arg; regs.rbp = 0;
    regs.r8  = 0; regs.r9  = 0; regs.r10 = 0; regs.r11 = 0;
    regs.r12 = 0; regs.r13 = 0; regs.r14 = 0; regs.r15 = 0;
    regs.rip    = entry;
    regs.cs     = 0x08;    //kCS
    regs.ss     = 0x10;    //kDS
    regs.rsp    = 0;       //completado en initializeKernelStack
    regs.rflags = 0x202;
}

//Escribe KernelStackTop64 en el top de la kernel stack.
//Para kernel tasks: coloca &kernel_thread_exit justo antes del frame como
//ret addr de la funcion de thread, y apunta userRsp ahi.
u64 X64ThreadContext::initializeKernelStack(u8* stackBase, u64 stackTop) {
    (void) stackBase;

    //Para kernel tasks, 8 bytes antes del frame guardamos kernel_thread_exit
    //como return address de la funcion. userRsp apunta a ese slot.
    bool isKernel = (regs.cs == 0x08);
    u64  userRsp  = regs.rsp;

    if (isKernel) {
        u64* retSlot = (u64*)(stackTop - sizeof(KernelStackTop64)) - 1;
        *retSlot = (u64)(uptr) kernel_thread_exit;
        userRsp  = (u64)(uptr) retSlot;
    }

    core.log.printf("[x64ctx] initKernelStack: isKernel=%i stackTop=%h userRsp=%h entry=%h/n",
                    (int)isKernel, (u32)stackTop, (u32)userRsp, (u32)regs.rip);

    //Bug detector: un kernel task con userRsp=0 crashearia al primer push (RSP==-8)
    if (isKernel && userRsp == 0) {
        core.log.printf("[x64ctx] FATAL: kernel task userRsp==0 (stackTop=%h)/n", (u32)stackTop);
        asm volatile("cli; hlt");
    }

    KernelStackTop64* frame = (KernelStackTop64*)(stackTop - sizeof(KernelStackTop64));

    //Frame que popea switch_context (ret aterriza en thread_start_asm)
    frame->savedRflags = 0x002;   //IF=0; iretq de thread restaurara userRflags
    frame->savedRbx    = 0;
    frame->savedR12    = 0;
    frame->savedR13    = 0;
    frame->savedR14    = 0;
    frame->savedR15    = 0;
    frame->savedRbp    = 0;
    frame->retAddress  = (u64)(uptr) &thread_start_asm;

    //Frame RESTORE_REGS (pop rax, rbx, rcx, rdx, rsi, rdi, rbp, r8..r15)
    frame->userRax  = regs.rax;
    frame->userRbx  = regs.rbx;
    frame->userRcx  = regs.rcx;
    frame->userRdx  = regs.rdx;
    frame->userRsi  = regs.rsi;
    frame->userRdi  = regs.rdi;   //arg para kernel tasks (SysV: 1er param en rdi)
    frame->userRbp  = regs.rbp;
    frame->userR8   = regs.r8;
    frame->userR9   = regs.r9;
    frame->userR10  = regs.r10;
    frame->userR11  = regs.r11;
    frame->userR12  = regs.r12;
    frame->userR13  = regs.r13;
    frame->userR14  = regs.r14;
    frame->userR15  = regs.r15;

    //Frame iretq (CPU consume estos 5 qwords)
    frame->userRip    = regs.rip;
    frame->userCs     = regs.cs;
    frame->userRflags = regs.rflags;
    frame->userRsp    = userRsp;
    frame->userSs     = regs.ss;

    return (u64)(uptr) frame;
}

//Captura estado desde el frame de IRQ/syscall x64 rbp-relativo.
//Layout desde rbp: [rbp]=saved_rbp, [rbp+8]=retaddr, [rbp+16..rbp+128]=SAVE_REGS
//rax en [rbp+16], rbx en [rbp+24], ..., r15 en [rbp+128]
void X64ThreadContext::saveInterruptFrame(void* frameBase) {
    u64* rbp = (u64*) frameBase;
    regs.rax    = rbp[2];
    regs.rbx    = rbp[3];
    regs.rcx    = rbp[4];
    regs.rdx    = rbp[5];
    regs.rsi    = rbp[6];
    regs.rdi    = rbp[7];
    regs.rbp    = rbp[8];
    regs.r8     = rbp[9];
    regs.r9     = rbp[10];
    regs.r10    = rbp[11];
    regs.r11    = rbp[12];
    regs.r12    = rbp[13];
    regs.r13    = rbp[14];
    regs.r14    = rbp[15];
    regs.r15    = rbp[16];
    regs.rip    = rbp[17];   //iretq frame: RIP
    regs.cs     = rbp[18];
    regs.rflags = rbp[19];
    regs.rsp    = rbp[20];
    regs.ss     = rbp[21];
}
