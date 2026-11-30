#include "X64Debug.h"

//Capture layout x64 (indices en registers[]):
//  0=RAX  1=RBX  2=RCX  3=RDX  4=RSI  5=RDI  6=RBP
//  7=CR0  8=CR2  9=CR3  10=R8  11=R9  12=R10  13=R11  14=R12  15=R13
//IP=RIP (via call+pop trick en 64-bit) SP=RSP FLAGS=RFLAGS.
void X64Debug::captureRegisters(RegisterDump& dump) {
    u64 rax, rbx, rcx, rdx, rsi, rdi, rbp, rsp;
    u64 rip, rflags;
    u64 cr0, cr2, cr3;
    u64 r8, r9, r10, r11, r12, r13;
    asm volatile("movq %%rax, %0" : "=r"(rax));
    asm volatile("movq %%rbx, %0" : "=r"(rbx));
    asm volatile("movq %%rcx, %0" : "=r"(rcx));
    asm volatile("movq %%rdx, %0" : "=r"(rdx));
    asm volatile("movq %%rsi, %0" : "=r"(rsi));
    asm volatile("movq %%rdi, %0" : "=r"(rdi));
    asm volatile("movq %%rbp, %0" : "=r"(rbp));
    asm volatile("movq %%rsp, %0" : "=r"(rsp));
    asm volatile("call 1f\n1: popq %0" : "=r"(rip));
    asm volatile("pushfq\npopq %0"     : "=r"(rflags));
    asm volatile("movq %%cr0, %0"      : "=r"(cr0));
    asm volatile("movq %%cr2, %0"      : "=r"(cr2));
    asm volatile("movq %%cr3, %0"      : "=r"(cr3));
    asm volatile("movq %%r8,  %0"      : "=r"(r8));
    asm volatile("movq %%r9,  %0"      : "=r"(r9));
    asm volatile("movq %%r10, %0"      : "=r"(r10));
    asm volatile("movq %%r11, %0"      : "=r"(r11));
    asm volatile("movq %%r12, %0"      : "=r"(r12));
    asm volatile("movq %%r13, %0"      : "=r"(r13));

    dump.ip           = rip;
    dump.sp           = rsp;
    dump.flags        = rflags;
    dump.registers[0]  = rax;
    dump.registers[1]  = rbx;
    dump.registers[2]  = rcx;
    dump.registers[3]  = rdx;
    dump.registers[4]  = rsi;
    dump.registers[5]  = rdi;
    dump.registers[6]  = rbp;
    dump.registers[7]  = cr0;
    dump.registers[8]  = cr2;
    dump.registers[9]  = cr3;
    dump.registers[10] = r8;
    dump.registers[11] = r9;
    dump.registers[12] = r10;
    dump.registers[13] = r11;
    dump.registers[14] = r12;
    dump.registers[15] = r13;
}
