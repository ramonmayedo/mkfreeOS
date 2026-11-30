#ifndef X64THREADCONTEXT_H
#define X64THREADCONTEXT_H

#include "../IArchThreadContext.h"
#include "includes/reg.h"

class X64ThreadContext : public IArchThreadContext {
public:
    RegX64 regs;
    //Thread usuario: iretq CPL0 → CPL3, 5 qwords de frame (RIP,CS,RFLAGS,RSP,SS).
    X64ThreadContext(u64 entryPoint, u64 userStack);
    //Kernel task: iretq CPL0 → CPL0; arg llega via rdi (SysV ABI).
    X64ThreadContext(u64 entryPoint, u64 arg, bool isKernelTask);
    u64  initializeKernelStack(u8* stackBase, u64 stackTop) override;
    void saveInterruptFrame(void* frameBase) override;
};

#endif
