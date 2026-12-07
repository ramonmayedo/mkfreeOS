;Copyright (C) 2019  Ramón Mayedo Morales (mkfreeos@gmail.com)
;
;This program is free software: you can redistribute it and/or modify
;it under the terms of the GNU General Public License as published by
;the Free Software Foundation, either version 3 of the License, or
;(at your option) any later version.
;
;Trampolin SMP para Application Processors (APs) en x64.
;La CPU AP arranca en real mode 16-bit; este codigo la sube a long mode 64-bit.
;
;Fases:
;  [16-bit] CLI + GDT temporal → CR0.PE=1 → far jmp a 32-bit
;  [32-bit] Cargar pml4Phys en CR3, habilitar PAE+LME+PG, cargar GDT64 del kernel
;           → far jmp a 64-bit
;  [64-bit] Recargar segmentos, cargar RSP del area de datos, LTR 0x28,
;           escribir numero magico, JMP [bootCpusCode]
;
;El area de datos (PtrBootCpusData64) se escribe en el offset 492 del binario
;antes de enviar el SIPI. Layout:
;  offset 492: KGDT64 — struct { u16 gdtrLimit; u32 gdtrBase; }  (6 bytes para lgdt en 32-bit)
;  offset 498: u16 pad
;  offset 500: u64 stackCpu
;  offset 508: u32 pml4Phys
;  offset 512: u32 pad2
;  offset 516: u64 bootCpusCode
;  offset 524: u16 bootCPUmagicNumber

[BITS 16]
[ORG 0x1000]
    CLI
    LGDT [GDTAP_PTR]          ; GDT temporal para subir a modo protegido 32-bit
    MOV EAX, CR0
    OR  EAX, 0x1
    MOV CR0, EAX
    JMP SHORT $+2             ; vaciar pipeline (recomendado por Intel)
    JMP 0x8:MODO32

align 8
GDTAP_TABLE:
    DQ 0                              ; null
    DQ 0x00CF9A000000FFFF             ; CS 32-bit flat
    DQ 0x00CF92000000FFFF             ; DS 32-bit flat
GDTAP_END:
GDTAP_PTR:
    DW GDTAP_END - GDTAP_TABLE - 1
    DD GDTAP_TABLE

[BITS 32]
MODO32:
    MOV AX, 0x10
    MOV DS, AX
    MOV ES, AX
    MOV FS, AX
    MOV GS, AX
    MOV SS, AX

    ; Cargar PML4 del area de datos (escrita por Smp antes del SIPI)
    MOV EAX, DWORD [pml4Phys]
    MOV CR3, EAX

    ; Habilitar PAE (CR4 bit 5)
    MOV EAX, CR4
    OR  EAX, (1 << 5)
    MOV CR4, EAX

    ; Habilitar LME en EFER (MSR 0xC0000080, bit 8)
    MOV ECX, 0xC0000080
    RDMSR
    OR  EAX, (1 << 8)
    WRMSR

    ; Habilitar paginacion (CR0.PG) → CPU en compatibility mode.
    ; Limpiar CD(bit30) y NW(bit29) que vienen en 1 tras RESET.
    MOV EAX, CR0
    AND EAX, 0x9FFFFFFF     ; limpiar CD y NW
    OR  EAX, 0x80000000     ; setear PG
    MOV CR0, EAX

    ; Cargar GDT64 del kernel desde el area de datos
    ; lgdt en 32-bit lee 6 bytes: 2-byte limit + 4-byte base (zero-extendido a 64-bit)
    LGDT [KGDT64]
    ; Saltar al segmento de codigo 64-bit (kCS = selector 0x08)
    JMP 0x8:AP_LONG64

[BITS 64]
AP_LONG64:
    ; Recargar segmentos de datos (kDS = 0x10)
    MOV AX, 0x10
    MOV DS, AX
    MOV ES, AX
    MOV SS, AX
    XOR AX, AX
    MOV FS, AX
    MOV GS, AX

    ; Cargar pila per-AP desde el area de datos
    MOV RSP, QWORD [stackCpu]

    ; Cargar TSS de este AP (selector 0x28 = index 5 de la GDT64 del kernel)
    MOV AX, 0x28
    LTR AX

    ; Escribir numero magico → smp.cc sabe que esta CPU esta lista
    MOV WORD [bootCPUmagicNumber], 0x0507

    ; Saltar al handler C del AP (c_bootCpus en IntFunction.cc)
    JMP QWORD [bootCpusCode]

; Padding hasta offset 492 (usado por el kernel para localizar el area de datos)
TIMES 492 - ($-$$) DB 0

; Area de datos — PtrBootCpusData64 (escrita por Smp::initializedCPUs antes del SIPI)
KGDT64:                     ; lgdt pointer en formato 32-bit (limit 2B + base 4B)
    DW 0                    ; gdtrLimit
    DD 0                    ; gdtrBase (32-bit — la GDT del kernel esta < 4GB)
                            ; offset 498
    DW 0                    ; padding para alinear stackCpu a 8 bytes
stackCpu:                   ; offset 500
    DQ 0                    ; pila del AP en el kernel heap
pml4Phys:                   ; offset 508
    DD 0                    ; direccion fisica de la PML4 del kernel
    DD 0                    ; padding (alinear bootCpusCode a 8 bytes)
bootCpusCode:               ; offset 516
    DQ 0                    ; puntero a c_bootCpus
bootCPUmagicNumber:         ; offset 524
    DW 0x0507               ; AP lo pone a 0x0507 cuando esta lista
