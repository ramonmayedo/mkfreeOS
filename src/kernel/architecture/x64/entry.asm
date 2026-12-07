;Copyright (C) 2019  Ramón Mayedo Morales (mkfreeos@gmail.com)
;
;This program is free software: you can redistribute it and/or modify
;it under the terms of the GNU General Public License as published by
;the Free Software Foundation, either version 3 of the License, or
;(at your option) any later version.
;
;Punto de entrada del kernel x64. El bootloader deja el CPU en modo protegido
;32-bit (CR0.PE=1, CR0.PG=0) con el kernel cargado en 0x100000. Este codigo
;construye las tablas de paginas: PML4/0x1000, PD/0x3000, PDPT/0x4000
;(0x2000 queda intacto — contiene el mapa E820 del bootloader), habilita long mode y
;salta a 64-bit antes de llamar a start().

[BITS 32]
extern _Z5startv
extern __init_array_start
extern __init_array_end
global kernel_entry

section .text
kernel_entry:
    ; Limpiar PML4 (0x1000), PD (0x3000) y PDPT (0x4000) por separado.
    ; IMPORTANTE: NO borrar 0x2000 — el bootloader guarda el mapa E820 ahi.
    mov edi, 0x1000
    xor eax, eax
    mov ecx, (0x1000 / 4)    ; solo PML4 (4 KB)
    rep stosd
    mov edi, 0x3000
    mov ecx, (0x1000 / 4)    ; solo PD (4 KB)
    rep stosd
    mov edi, 0x4000
    mov ecx, (0x1000 / 4)    ; solo PDPT (4 KB)
    rep stosd

    ; PML4[0] → PDPT en 0x4000 (PRESENT | WRITE)
    mov dword [0x1000], 0x4003
    mov dword [0x1004], 0

    ; PDPT[0] → PD en 0x3000 (PRESENT | WRITE)
    mov dword [0x4000], 0x3003
    mov dword [0x4004], 0

    ; PD[0..31] → 32 hugepages 2MB, identity map 0-64MB (PRESENT | WRITE | PS)
    ; 64 MB cubre el heap del kernel durante el arranque sin que VMM tome control.
    xor ecx, ecx
.pd_loop:
    mov eax, ecx
    shl eax, 21         ; hugepage i empieza en i × 2MB
    or  eax, 0x83       ; PRESENT | WRITE | PS (2MB hugepage)
    mov [0x3000 + ecx*8], eax
    mov dword [0x3004 + ecx*8], 0
    inc ecx
    cmp ecx, 32         ; 32 × 2MB = 64MB
    jl  .pd_loop

    ; Cargar CR3 con la PML4
    mov eax, 0x1000
    mov cr3, eax

    ; Habilitar PAE (CR4 bit 5)
    mov eax, cr4
    or  eax, (1 << 5)
    mov cr4, eax

    ; Habilitar LME en EFER (MSR 0xC0000080, bit 8)
    mov ecx, 0xC0000080
    rdmsr
    or  eax, (1 << 8)
    wrmsr

    ; Habilitar paginacion (CR0.PG bit 31) → CPU entra en compatibility mode.
    ; CR0 tras RESET tiene CD(bit30)=1 y NW(bit29)=1 — limpiarlos habilita la cache.
    mov eax, cr0
    and eax, 0x9FFFFFFF     ; limpiar CD y NW
    or  eax, (1 << 31)      ; setear PG
    mov cr0, eax

    ; Cargar GDT64 y saltar al segmento de codigo 64-bit (0x08)
    lgdt [gdt64_ptr]
    jmp  0x08:long_mode_entry

[BITS 64]
long_mode_entry:
    ; Recargar segmentos con kDS (0x10); FS/GS en null (no usados aun)
    mov ax, 0x10
    mov ds, ax
    mov es, ax
    mov ss, ax
    xor ax, ax
    mov fs, ax
    mov gs, ax

    ; Pila provisional antes de que X64Cpu::initialize() fije la definitiva
    mov rsp, 0x9FFF0

    ; Ejecutar constructores globales (punteros de 8 bytes en ELF64)
    mov rbx, __init_array_start
.ctor_loop:
    cmp  rbx, __init_array_end
    jae  .ctors_done
    call [rbx]
    add  rbx, 8
    jmp  .ctor_loop
.ctors_done:
    call _Z5startv
.halt:
    cli
    hlt
    jmp .halt

; GDT minima embebida — solo kCS y kDS para la transicion a long mode.
; ModeProtected::initGdt() reemplaza el GDTR con la GDT completa del kernel.
align 8
gdt64:
    dq 0x0000000000000000    ; 0x00: null
    dq 0x00209A0000000000    ; 0x08: kCS — 64-bit code (L=1, P=1, DPL=0)
    dq 0x0000920000000000    ; 0x10: kDS — data (P=1, DPL=0, W=1)
gdt64_end:
gdt64_ptr:
    dw gdt64_end - gdt64 - 1
    dd gdt64
