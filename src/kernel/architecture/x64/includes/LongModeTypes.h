#ifndef LONGMODETYPES_H
#define LONGMODETYPES_H

#include "../../../defines/types.h"

//---- GDT 64-bit ---------------------------------------------------------------

//Descriptor estandar de 8 bytes (null, kCS, kDS, uCS, uDS).
//Base y limit se ignoran en long mode para segmentos de codigo/datos.
struct GdtDescriptor64 {
    u16 limit0_15;
    u16 base0_15;
    u8  base16_23;
    u8  access;    //P | DPL | S | Type
    u8  gran;      //G | D | L | AVL | Limit[19:16]
    u8  base24_31;
} __attribute__((packed));

//Descriptor de sistema TSS en 64-bit ocupa 16 bytes (dos entradas GDT contiguas).
struct TssDescriptor64 {
    GdtDescriptor64 low;   //bytes 0-7: limit + base[31:0] + access + gran
    u32 base_hi;           //bytes 8-11: base[63:32]
    u32 reserved;          //bytes 12-15: siempre 0
} __attribute__((packed));

//GDTR en 64-bit: limit 2 bytes + base 8 bytes = 10 bytes total.
struct Gdtr64 {
    u16 limit;
    u64 base;
} __attribute__((packed));

//---- IDT 64-bit ---------------------------------------------------------------

//Descriptor de gate 64-bit: 16 bytes.
//offset = handler_low | (handler_hi << 32).
struct IdtDescriptor64 {
    u16 offset0_15;
    u16 selector;
    u8  ist;        //IST field (bits 2:0); resto reservado
    u8  type_attr;  //P | DPL | 0 | tipo (0xEE=intgate DPL3, 0x8E=intgate DPL0, 0xEF=trapgate DPL3)
    u16 offset16_31;
    u32 offset32_63;
    u32 reserved;
} __attribute__((packed));

//IDTR identico al GDTR (limit 2 + base 8 = 10 bytes).
typedef Gdtr64 Idtr64;

//---- TSS 64-bit ---------------------------------------------------------------

//Task State Segment 64-bit: 104 bytes (Intel SDM Vol.3, §7.7).
//rsp0 es el mas importante: pila de kernel al entrar desde ring 3 (syscall/IRQ).
struct Tss64 {
    u32 reserved0;
    u64 rsp0;      //kernel stack para ring 0
    u64 rsp1;
    u64 rsp2;
    u64 reserved1;
    u64 ist[7];    //Interrupt Stack Table — no usado por ahora
    u64 reserved2;
    u16 reserved3;
    u16 iopb_offset;   //offset del IOPB desde la base del TSS (0 = sin IOPB)
} __attribute__((packed));

//---- Constantes de tipo de gate -----------------------------------------------
#define MP64_INTGATE  0x8E   //P=1, DPL=0, type=1110 (64-bit interrupt gate)
#define MP64_TRAPGATE 0x8F   //P=1, DPL=0, type=1111 (64-bit trap gate)
#define MP64_IDTSIZE  256

#endif
