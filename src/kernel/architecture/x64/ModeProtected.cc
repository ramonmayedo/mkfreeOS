#include "ModeProtected.h"
#include "X64Components.h"
#include "../intel/IrqVectors.h"
#include "../../libs/collections/KMemory.h"
#include "../../core/memory/VirtualMemory.h"

extern X64Components x64;

ModeProtected::ModeProtected() {}

void ModeProtected::initGdtDescriptor(u64 base, u32 limit, u8 access, u8 gran, GdtDescriptor64 *d) {
    d->limit0_15 = (u16)(limit & 0xFFFF);
    d->base0_15  = (u16)(base  & 0xFFFF);
    d->base16_23 = (u8)((base >> 16) & 0xFF);
    d->access    = access;
    d->gran      = (u8)(gran | ((limit >> 16) & 0x0F));
    d->base24_31 = (u8)((base >> 24) & 0xFF);
}

void ModeProtected::initTssDescriptor(u64 base, TssDescriptor64 *d) {
    u32 limit = sizeof(Tss64) - 1;
    //Parte baja: igual a un GdtDescriptor64 normal
    initGdtDescriptor(base, limit, 0x89 /*TSS64 disponible, DPL=0*/, 0x00, &d->low);
    //Parte alta: base[63:32]
    d->base_hi  = (u32)(base >> 32);
    d->reserved = 0;
}

void ModeProtected::initIdtDescriptor(u16 selector, u64 offset, u8 typeAttr, IdtDescriptor64 *d) {
    d->offset0_15  = (u16)(offset & 0xFFFF);
    d->selector    = selector;
    d->ist         = 0;
    d->type_attr   = typeAttr;
    d->offset16_31 = (u16)((offset >> 16) & 0xFFFF);
    d->offset32_63 = (u32)((offset >> 32) & 0xFFFFFFFF);
    d->reserved    = 0;
}

void ModeProtected::initGdt(Cpus* cpu) {
    //0x00: null
    initGdtDescriptor(0, 0, 0x00, 0x00, &cpu->kgdt[0]);
    //0x08: kCS — 64-bit code, ring 0 (L=1, D=0)
    initGdtDescriptor(0, 0, 0x9A, 0x20, &cpu->kgdt[1]);
    //0x10: kDS — data, ring 0
    initGdtDescriptor(0, 0, 0x92, 0x00, &cpu->kgdt[2]);
    //0x18: uDS — data, ring 3
    initGdtDescriptor(0, 0, 0xF2, 0x00, &cpu->kgdt[3]);
    //0x20: uCS — 64-bit code, ring 3 (L=1, D=0)
    initGdtDescriptor(0, 0, 0xFA, 0x20, &cpu->kgdt[4]);
    //0x28: TSS descriptor (16 bytes, ocupa 2 slots GDT)
    initTssDescriptor((u64)&cpu->tss, &cpu->tssdesc);

    cpu->gdtr.limit = (u16)(sizeof(GdtDescriptor64) * 5 + sizeof(TssDescriptor64) - 1);
    cpu->gdtr.base  = (u64)cpu->kgdt;
    asm volatile("lgdt %0" : : "m"(cpu->gdtr) : "memory");

    //Recargar CS via far-return (unico mecanismo en 64-bit para cambiar CS)
    asm volatile(
        "lea 1f(%%rip), %%rax \n"
        "pushq $0x08          \n"   // kCS selector
        "pushq %%rax          \n"   // retorno a la etiqueta 1f
        "lretq                \n"
        "1:                   \n"
        : : : "rax", "memory"
    );
    //Recargar segmentos de datos
    asm volatile(
        "movw $0x10, %%ax \n"
        "movw %%ax, %%ds  \n"
        "movw %%ax, %%es  \n"
        "movw %%ax, %%ss  \n"
        "xorw %%ax, %%ax  \n"
        "movw %%ax, %%fs  \n"
        "movw %%ax, %%gs  \n"
        : : : "ax", "memory"
    );
}

extern u64 asm_passint;
extern u64 asm_int_keyboard;
extern u64 asm_int_timer;
extern u64 asm_lapic_timer;
extern u64 asm_ipi_reschedule;
extern u64 asm_int_disk0;
extern u64 asm_int_disk1;
extern u64 asm_gp;
extern u64 asm_page_fault;
extern u64 asm_syscall;
extern u64 asm_int_mouse_ps2;
extern u64 asm_fpu_error;
extern u64 asm_fpu_error_irq;
extern u64 asm_interrupt_apic_spurious;

void ModeProtected::initIdt() {
    for (int i = 0; i < MP64_IDTSIZE; i++)
        initIdtDescriptor(0x08, (u64)&asm_passint, MP64_INTGATE, &kidt[i]);

    initIdtDescriptor(0x08, (u64)&asm_gp,            MP64_INTGATE,  &kidt[11]);
    initIdtDescriptor(0x08, (u64)&asm_gp,            MP64_INTGATE,  &kidt[13]);
    initIdtDescriptor(0x08, (u64)&asm_page_fault,    MP64_INTGATE,  &kidt[14]);
    initIdtDescriptor(0x08, (u64)&asm_fpu_error,     MP64_INTGATE,  &kidt[16]);
    initIdtDescriptor(0x08, (u64)&asm_int_timer,     MP64_INTGATE,  &kidt[X86_IRQ_PIT_TIMER]);
    initIdtDescriptor(0x08, (u64)&asm_lapic_timer,   MP64_INTGATE,  &kidt[X86_IRQ_APIC_TIMER]);
    initIdtDescriptor(0x08, (u64)&asm_ipi_reschedule,MP64_INTGATE,  &kidt[X86_IRQ_RESCHED_IPI]);
    initIdtDescriptor(0x08, (u64)&asm_int_keyboard,  MP64_INTGATE,  &kidt[X86_IRQ_KEYBOARD]);
    initIdtDescriptor(0x08, (u64)&asm_int_mouse_ps2, MP64_INTGATE,  &kidt[X86_IRQ_MOUSE]);
    initIdtDescriptor(0x08, (u64)&asm_int_disk0,     MP64_INTGATE,  &kidt[X86_IRQ_DISK_0]);
    initIdtDescriptor(0x08, (u64)&asm_int_disk1,     MP64_INTGATE,  &kidt[X86_IRQ_DISK_1]);
    initIdtDescriptor(0x08, (u64)&asm_fpu_error_irq, MP64_INTGATE,  &kidt[X86_IRQ_FPU_ERROR]);
    initIdtDescriptor(0x08, (u64)&asm_interrupt_apic_spurious, MP64_INTGATE, &kidt[0x3F]);
    initIdtDescriptor(0x08, (u64)&asm_passint,       MP64_TRAPGATE, &kidt[48]);
    initIdtDescriptor(0x08, (u64)&asm_syscall,       MP64_TRAPGATE, &kidt[128]);

    kidtr.limit = (u16)(MP64_IDTSIZE * sizeof(IdtDescriptor64) - 1);
    kidtr.base  = (u64)kidt;
    asm volatile("lidt %0" : : "m"(kidtr) : "memory");
}

void ModeProtected::loadIdt() {
    asm volatile("lidt %0" : : "m"(kidtr) : "memory");
}

void ModeProtected::initGDTCpus(Cpus* cpu) {
    //Copiar los 5 descriptores comunes del BSP (null, kCS, kDS, uDS, uCS)
    kMemory.memcpy((char*)cpu->kgdt, (char*)x64.cpu[0]->kgdt, sizeof(GdtDescriptor64) * 5);
    //TSS propio de este AP
    initTssDescriptor((u64)&cpu->tss, &cpu->tssdesc);
    cpu->gdtr.limit = (u16)(sizeof(GdtDescriptor64) * 5 + sizeof(TssDescriptor64) - 1);
    cpu->gdtr.base  = (u64)cpu->kgdt;
    cpu->kstack     = (u64)(uptr)virtualMemory->getKernelPagePool()->allocatePage() - 16;
    cpu->tss.rsp0   = cpu->kstack;
}
