#ifndef REG64_H
#define REG64_H
#include "../../../defines/types.h"

//Snapshot de registros x64 usado por X64ThreadContext (regs field).
struct RegX64 {
    u64 rax, rbx, rcx, rdx;
    u64 rsi, rdi, rbp;
    u64 r8, r9, r10, r11, r12, r13, r14, r15;
    u64 rip, rflags;
    u64 rsp;
    u64 cs, ss;
};

//Layout del top de la kernel stack para el primer activation de un thread x64.
//Los campos estan en ORDEN DE LECTURA: primero popea switch_context, luego
//thread_start_asm hace RESTORE_REGS y finalmente iretq consume el frame CPU.
//
//Orden de pop en switch_context (popfq/pop..rbp/ret):
//  savedRflags → rbx → r12 → r13 → r14 → r15 → rbp → retAddress (ret)
//
//Orden de pop en RESTORE_REGS (pop rax..r15):
//  userRax → rbx → rcx → rdx → rsi → rdi → rbp → r8..r15
//
//Finalmente iretq consume el frame de 5 qwords: RIP, CS, RFLAGS, RSP, SS.
struct KernelStackTop64 {
    //Frame que popea switch_context
    u64 savedRflags;   //popfq
    u64 savedRbx;
    u64 savedR12;
    u64 savedR13;
    u64 savedR14;
    u64 savedR15;
    u64 savedRbp;
    u64 retAddress;    //= &thread_start_asm (ret aterriza aqui)
    //Frame RESTORE_REGS (en orden de pop: rax primero)
    u64 userRax;
    u64 userRbx;
    u64 userRcx;
    u64 userRdx;
    u64 userRsi;
    u64 userRdi;
    u64 userRbp;
    u64 userR8;
    u64 userR9;
    u64 userR10;
    u64 userR11;
    u64 userR12;
    u64 userR13;
    u64 userR14;
    u64 userR15;
    //Frame iretq (CPU lo consume)
    u64 userRip;
    u64 userCs;
    u64 userRflags;
    u64 userRsp;
    u64 userSs;
} __attribute__((packed));

#endif
