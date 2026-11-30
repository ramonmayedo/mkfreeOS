#ifndef X86THREADCONTEXT_H
#define X86THREADCONTEXT_H

#include "../IArchThreadContext.h"
#include "includes/reg.h"

//Contexto per-thread x86. Los constructores popan `regs` con lo que iret
//consumira; `initializeKernelStack` copia `regs` al frame sin bifurcar.
//La distincion "kernel vs user" NO vive aqui — vive en Process::addressSpace.
class X86ThreadContext : public IArchThreadContext {
public:
    RegX86 regs;
    //User thread: iret CPL0->CPL3, popa esp/ss como user stack real.
    X86ThreadContext(u32 entryPoint, u32 userStack);
    //Kernel task: iret intra-anillo (CPL0->CPL0) NO popa esp/ss. Los slots
    //se reutilizan como [dummy_ret_addr, arg] para cdecl del fn. El bool es
    //solo tag para diferenciar overload.
    X86ThreadContext(u32 entryPoint, u32 arg, bool isKernelTask);
    u64  initializeKernelStack(u8* stackBase, u64 stackTop) override;
    void saveInterruptFrame(void* frameBase) override;
};

#endif
