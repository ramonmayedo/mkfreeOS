;Copyright (C) 2019  Ramón Mayedo Morales (mkfreeos@gmail.com)
;
;This program is free software: you can redistribute it and/or modify
;it under the terms of the GNU General Public License as published by
;the Free Software Foundation, either version 3 of the License, or
;(at your option) any later version.
;
;ISRs y context switch para x64. En long mode no hay PUSHA/POPA; se salvan
;manualmente los 15 registros de proposito general. El frame de iretq que la
;CPU empuja incluye: RIP, CS, RFLAGS, RSP, SS (siempre los 5, CPL0 y CPL3).
;Excepciones con codigo de error: add rsp,8 para descartarlo antes de iretq.

[BITS 64]

%macro SAVE_REGS 0
    push r15
    push r14
    push r13
    push r12
    push r11
    push r10
    push r9
    push r8
    push rbp
    push rdi
    push rsi
    push rdx
    push rcx
    push rbx
    push rax
%endmacro

%macro RESTORE_REGS 0
    pop rax
    pop rbx
    pop rcx
    pop rdx
    pop rsi
    pop rdi
    pop rbp
    pop r8
    pop r9
    pop r10
    pop r11
    pop r12
    pop r13
    pop r14
    pop r15
%endmacro

;---- ISRs genericas -----------------------------------------------------------

extern c_passint
global asm_passint
asm_passint:
    SAVE_REGS
    call c_passint
    RESTORE_REGS
    iretq

extern c_int_timer
global asm_int_timer
asm_int_timer:
    cli
    SAVE_REGS
    call c_int_timer
    RESTORE_REGS
    iretq

;LAPIC timer: EOI enviado dentro de c_lapic_timer via lapic.eoi()
extern c_lapic_timer
global asm_lapic_timer
asm_lapic_timer:
    cli
    SAVE_REGS
    call c_lapic_timer
    RESTORE_REGS
    iretq

;IPI de reschedule: EOI + IRETQ. El wake del hlt en SchedulerService::schedule
;ocurre por retorno del ISR — pickNext() re-corre. Si el CPU estaba ejecutando
;un thread, este resume y el nuevo thread esperara al proximo tick del LAPIC.
extern c_ipi_reschedule
global asm_ipi_reschedule
asm_ipi_reschedule:
    cli
    SAVE_REGS
    call c_ipi_reschedule
    RESTORE_REGS
    iretq

extern c_int_keyboard
global asm_int_keyboard
asm_int_keyboard:
    cli
    SAVE_REGS
    call c_int_keyboard
    RESTORE_REGS
    iretq

extern c_int_disk0
global asm_int_disk0
asm_int_disk0:
    cli
    SAVE_REGS
    call c_int_disk0
    RESTORE_REGS
    iretq

extern c_int_disk1
global asm_int_disk1
asm_int_disk1:
    cli
    SAVE_REGS
    call c_int_disk1
    RESTORE_REGS
    iretq

;GP y Page Fault empujan error code antes de RIP en el frame de iretq.
;Descartamos el error code con add rsp,8 antes del iretq.
extern c_gp
global asm_gp
asm_gp:
    cli
    SAVE_REGS
    call c_gp
    RESTORE_REGS
    add rsp, 8    ; descartar error code del GP
    iretq

extern c_page_fault
global asm_page_fault
asm_page_fault:
    cli
    SAVE_REGS
    call c_page_fault
    RESTORE_REGS
    add rsp, 8    ; descartar error code del PF
    iretq

;Syscall via int 0x80 (TRAPGATE — CPU no toca IF al entrar).
;Ver comentario de asm_syscall en x86/star.asm sobre preempcion durante syscall.
extern c_syscall
global asm_syscall
asm_syscall:
    SAVE_REGS
    call c_syscall
    RESTORE_REGS
    sti
    iretq

extern c_mouse_ps2
global asm_int_mouse_ps2
asm_int_mouse_ps2:
    cli
    SAVE_REGS
    call c_mouse_ps2
    RESTORE_REGS
    iretq

global asm_interrupt_apic_spurious
asm_interrupt_apic_spurious:
    iretq

global asm_fpu_error
asm_fpu_error:
    fnclex
    iretq

global asm_fpu_error_irq
asm_fpu_error_irq:
    fnclex
    iretq

;=== Context switch x64 ========================================================
;Cambia el contexto de kernel de un thread a otro. Preserva la call chain
;intacta. Salva solo callee-saved (System V AMD64 ABI): rbx, rbp, r12-r15, rflags.
;
;C signature: void switch_context(u64* prev_kesp_ptr, u64 next_kesp)
;  rdi = prev_kesp_ptr: donde guardar el RSP del thread saliente (NULL en 1er switch)
;  rsi = next_kesp:     RSP del thread entrante
global switch_context
switch_context:
    push rbp
    push r15
    push r14
    push r13
    push r12
    push rbx
    pushfq
    ; Stack layout tras el prologo (top → bottom):
    ;   [rsp+0]   rflags
    ;   [rsp+8]   rbx
    ;   [rsp+16]  r12
    ;   [rsp+24]  r13
    ;   [rsp+32]  r14
    ;   [rsp+40]  r15
    ;   [rsp+48]  rbp
    ;   [rsp+56]  return address (del caller)
    test rdi, rdi
    jz   .load             ; NULL → saltar save (1er switch o idle CPU)
    mov  [rdi], rsp        ; guardar RSP actual como kesp del thread saliente
.load:
    mov  rsp, rsi          ; cargar RSP del thread entrante
    popfq
    pop  rbx
    pop  r12
    pop  r13
    pop  r14
    pop  r15
    pop  rbp
    ret                    ; salta a la kernel RIP que el thread entrante tenia

;Punto de entrada al 1er activation de un thread nuevo. Layout en el top de la
;pila (escrito por X64ThreadContext::initializeKernelStack):
;   [RESTORE_REGS frame: rax..r15 (15 regs × 8 bytes)]
;   [iretq frame: RIP, CS, RFLAGS, RSP, SS]
;switch_context hizo `ret` y llego aqui; rsp apunta al primer reg del frame.
global thread_start_asm
thread_start_asm:
    RESTORE_REGS
    iretq               ; salta al entry point del thread (user o kernel)

;Codigo de trampolin SMP para los APs — ensamblado como BIN por CMakeLists.
;star.asm lo embebe con INCBIN para que el kernel lo copie en 0x1000 pre-SIPI.
global asm_bootCPUs
asm_bootCPUs:
    INCBIN "../kernel/architecture/x64/bootCPUs.o"
