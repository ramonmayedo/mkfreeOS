;Copyright (C) 2019  Ramón Mayedo Morales (mkfreeos@gmail.com)

;This program is free software: you can redistribute it and/or modify
;it under the terms of the GNU General Public License as published by
;the Free Software Foundation, either version 3 of the License, or
;(at your option) any later version.

;This program is distributed in the hope that it will be useful,
;but WITHOUT ANY WARRANTY; without even the implied warranty of
;MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
;GNU General Public License for more details.

;You should have received a copy of the GNU General Public License
;along with this program.  If not, see <http://www.gnu.org/licenses/>

use32

%macro	SAVE_REGS 0
	pushad
	push ds
	push es
	push fs
	push gs
	push ebx    ;se cambia a los descritores del kernel
	mov bx,0x10
	mov ds,bx
        mov es,bx
        mov fs,bx
        mov gs,bx
	pop ebx
%endmacro

%macro	RESTORE_REGS 0
	pop gs
	pop fs
	pop es
	pop ds
	popad
%endmacro

extern c_passint
global asm_passint
asm_passint:
	SAVE_REGS
	;call c_passint
	mov al,0x20
	out 0x20,al
	RESTORE_REGS
	iret
;-------------------Interrupciones por Hardware---------------------------------
extern c_int_timer
global asm_int_timer
asm_int_timer:
        cli
        SAVE_REGS
        call c_int_timer  ;procedimiento que atiende a las interrupciones por hardware
        mov al,0x20
	out 0x20,al
	RESTORE_REGS
	iret

;LAPIC timer handler: EOI se envia dentro de c_lapic_timer via lapic.eoi()
extern c_lapic_timer
global asm_lapic_timer
asm_lapic_timer:
        cli
        SAVE_REGS
        call c_lapic_timer
        RESTORE_REGS
        iret

;IPI de reschedule: EOI + IRET. El wake del hlt en SchedulerService::schedule
;ocurre por retorno del ISR — pickNext() re-corre. Si el CPU estaba ejecutando
;un thread, este resume y el nuevo thread esperara al proximo pick.
extern c_ipi_reschedule
global asm_ipi_reschedule
asm_ipi_reschedule:
        cli
        SAVE_REGS
        call c_ipi_reschedule
        RESTORE_REGS
        iret

extern c_int_keyboard
global asm_int_keyboard
asm_int_keyboard:
        cli
        SAVE_REGS
        call c_int_keyboard  ;procedimiento que atiende a las interrupciones por hardware
        mov al,0x20
	out 0x20,al
	RESTORE_REGS
	iret

extern c_int_disk0
global asm_int_disk0
asm_int_disk0:
        cli
        SAVE_REGS
        call c_int_disk0
        mov al,0x20
	out 0x20,al
	RESTORE_REGS
	iret

extern c_int_disk1
global asm_int_disk1
asm_int_disk1:
        cli
        SAVE_REGS
        call c_int_disk1
        mov al,0x20
	out 0xA0,al
	out 0x20,al
	RESTORE_REGS
	iret

extern c_gp
global asm_gp
asm_gp:
        cli
        SAVE_REGS
	call c_gp  ;procedimiento que atiende a las interrupciones por hardware
	RESTORE_REGS
        add esp,4
	iret

extern c_page_fault
global asm_page_fault
asm_page_fault:
        cli
        SAVE_REGS
	call c_page_fault
	RESTORE_REGS
        add esp,4
	iret

;Syscall vector 0x80 registrado como TRAPGATE en ModeProtected.cc — la CPU
;NO toca IF al entrar. IF llega con el estado de user mode (habilitadas).
;
;Deliberadamente NO hacemos `cli` en el prologo: dejamos el kernel preemptible
;durante syscalls (timer PIT preempta → scheduler puede hacer context switch
;→ mouse/keyboard IRQs se procesan → cursor vivo aunque un syscall dure mucho).
;
;Critical sections que necesiten atomicidad deben usar
;scheduler->disablePreemption() / enablePreemption() puntualmente (patron ya
;usado por AdminProcess::killCurrentProcess).
;
;`sti` en el epilogo se mantiene como safety net: si algun c_syscall deep-path
;hizo `cli` explicito y no lo restaura, aseguramos IF=1 antes del iret.
extern c_syscall
global asm_syscall
asm_syscall:
        SAVE_REGS
        call  c_syscall  ;procedimiento que atiende a las llamadas del sistema
        RESTORE_REGS
        sti
	iret

extern c_mouse_ps2
global asm_int_mouse_ps2
asm_int_mouse_ps2:
        cli
        SAVE_REGS
        call c_mouse_ps2  ;procedimiento que atiende a las interrupciones por hardware
        mov al,0x20
	out 0x20,al
	RESTORE_REGS
	iret

global asm_interrupt_apic_spurious
asm_interrupt_apic_spurious:
       nop
       iret

global asm_fpu_error
asm_fpu_error:
    fnclex
    iret

global asm_fpu_error_irq
asm_fpu_error_irq:
    fnclex
    mov al, 0x20
    out 0xA0, al
    out 0x20, al
    iret

;=== Refactor kernel stack per-thread (Fase B2) ===
;Cambia el contexto de kernel de un thread a otro. Preserva la call chain
;del kernel intacta. Salva solo callee-saved (System V ABI): ebx, esi, edi, ebp, eflags.
;
;C signature: void switch_context(u32 *prev_kesp_ptr, u32 next_kesp);
;  prev_kesp_ptr: donde guardar el kesp del thread saliente (puede ser NULL en 1er switch)
;  next_kesp:     el kesp del thread entrante
global switch_context
switch_context:
    push ebp
    push edi
    push esi
    push ebx
    pushfd
    ; Stack layout:
    ;   [esp+0]  eflags
    ;   [esp+4]  ebx
    ;   [esp+8]  esi
    ;   [esp+12] edi
    ;   [esp+16] ebp
    ;   [esp+20] return addr al caller
    ;   [esp+24] arg1 = prev_kesp_ptr
    ;   [esp+28] arg2 = next_kesp
    mov eax, [esp+24]        ; prev_kesp_ptr
    test eax, eax
    jz .load                  ; NULL -> saltar save (1er switch)
    mov [eax], esp            ; guardar esp actual como kesp del prev
.load:
    mov eax, [esp+28]        ; next_kesp
    mov esp, eax              ; cargar kesp del next
    popfd
    pop ebx
    pop esi
    pop edi
    pop ebp
    ret                       ; salta a la kernel EIP que next pusheo (o thread_start_asm)

;Punto de entrada al 1er activation de un thread nuevo. Layout esperado en la
;pila (top->bottom): [GS,FS,ES,DS user][8 regs para popad][EIP,CS,EFLAGS,ESP,SS
;iret frame]. Equivalente funcional a asm_restore (sin la EOI legacy al PIC).
;Cargamos segmentos user antes del iret para evitar la nulificacion CPL0->CPL3
;(Intel SDM Vol.3 §5.10.3), y popad restaura regs generales desde regX86.
global thread_start_asm
thread_start_asm:
    pop gs
    pop fs
    pop es
    pop ds
    popad                     ; restaura regs generales desde el frame bootstrap
    iret                      ; salto a modo usuario en el entry point del thread

global asm_bootCPUs ;Se carga como dato, esta seccion contiene el codigo de trampolin para inicializar los procesadores
asm_bootCPUs:
    INCBIN "../kernel/architecture/x86/bootCPUs.o"
