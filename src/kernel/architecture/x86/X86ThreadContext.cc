#include "X86ThreadContext.h"

extern "C" void thread_start_asm();
extern "C" void kernel_thread_exit();   //fallback si un kernel task hace return

X86ThreadContext::X86ThreadContext(u32 entry, u32 stack) {
    regs.eax = 0; regs.ebx = 0; regs.ecx = 0; regs.edx = 0;
    regs.esi = 0; regs.edi = 0; regs.ebp = 0;
    regs.esp = stack;
    regs.eip = entry;
    regs.cs  = 0x23;   // user code
    regs.ds  = 0x2B;   // user data
    regs.es  = 0x2B;
    regs.fs  = 0x2B;
    regs.ss  = 0x33;   // user stack
    regs.gs  = 0x2B;
    regs.eflags = 0x202;
}

//Kernel task. Iret sera intra-anillo (CPL0->CPL0) y NO popara ESP/SS,
//dejando ESP apuntando a los slots userEsp/userSs del frame KernelStackTop.
//Aprovechamos esos slots como [dummy_ret_addr, arg] para que fn(arg) tenga
//cdecl al arrancar. El bool es solo tag para diferenciar overload.
X86ThreadContext::X86ThreadContext(u32 entry, u32 arg, bool /*isKernelTask*/) {
    regs.eax = 0; regs.ebx = 0; regs.ecx = 0; regs.edx = 0;
    regs.esi = 0; regs.edi = 0; regs.ebp = 0;
    regs.esp = (u32) &kernel_thread_exit;   //dummy ret_addr — [esp] tras iret
    regs.eip = entry;
    regs.cs  = 0x08;   //kernel code
    regs.ds  = 0x10;   //kernel data
    regs.es  = 0x10;
    regs.fs  = 0x10;
    regs.ss  = arg;    //arg — [esp+4] tras iret (cdecl fn(arg))
    regs.gs  = 0x10;
    regs.eflags = 0x202;
}

//Coloca KernelStackTop en el top de la pila. Cuando switch_context haga
//popfd/pop callee-saved/ret -> thread_start_asm hace pop gs/fs/es/ds +
//popad -> iret que consume el frame IRET final.
//
//No bifurca kernel vs user — la diferencia esta codificada en regs:
//  user:   cs=0x1B, esp=user_esp, ss=0x33   → iret CPL0->CPL3 popa esp/ss.
//  kernel: cs=0x08, esp=dummy_ret, ss=arg   → iret CPL0->CPL0 NO popa esp/ss;
//                                             ESP queda en [dummy_ret, arg].
u64 X86ThreadContext::initializeKernelStack(u8* stackBase, u64 stackTop) {
    (void) stackBase;   //no usado hoy; el layout se calcula desde stackTop
    KernelStackTop* frame = (KernelStackTop*)((u32)stackTop - sizeof(KernelStackTop));
    //Frame iret
    frame->userSs        = regs.ss;
    frame->userEsp       = regs.esp;
    frame->userEflags    = regs.eflags;
    frame->userCs        = regs.cs;
    frame->userEip       = regs.eip;
    //Regs generales (popad)
    frame->userEax       = regs.eax;
    frame->userEcx       = regs.ecx;
    frame->userEdx       = regs.edx;
    frame->userEbx       = regs.ebx;
    frame->userEspDummy  = 0;                 //popad descarta
    frame->userEbp       = regs.ebp;
    frame->userEsi       = regs.esi;
    frame->userEdi       = regs.edi;
    //Segmentos (pop gs/fs/es/ds antes del iret)
    frame->userDs        = regs.ds;
    frame->userEs        = regs.es;
    frame->userFs        = regs.fs;
    frame->userGs        = regs.gs;
    //Frame que popea switch_context (ret + callee-saved + eflags)
    frame->retAddress    = (u32) &thread_start_asm;
    frame->savedEbp      = 0;
    frame->savedEdi      = 0;
    frame->savedEsi      = 0;
    frame->savedEbx      = 0;
    frame->savedEflags   = 0x002;             //IF=0 kernel context. IF=1 se restaura via iret desde userEflags
    return (u64)(u32) frame;
}

//Captura estado desde el frame de IRQ/syscall x86 (indexado ebp-relative).
void X86ThreadContext::saveInterruptFrame(void* frameBase) {
    u32* ebp = (u32*) frameBase;
    regs.gs     = ebp[2];
    regs.fs     = ebp[3];
    regs.es     = ebp[4];
    regs.ds     = ebp[5];
    regs.edi    = ebp[6];
    regs.esi    = ebp[7];
    regs.ebp    = ebp[8];
    regs.ebx    = ebp[10];
    regs.edx    = ebp[11];
    regs.ecx    = ebp[12];
    regs.eax    = ebp[13];
    regs.eip    = ebp[14];
    regs.cs     = ebp[15];
    regs.eflags = ebp[16];
    regs.esp    = ebp[17];
}
