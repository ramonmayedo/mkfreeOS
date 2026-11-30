[BITS 32]
extern _Z5startv
extern __init_array_start
extern __init_array_end
global kernel_entry

section .text
kernel_entry:
    mov  ebx, __init_array_start
.ctor_loop:
    cmp  ebx, __init_array_end
    jae  .ctors_done
    call [ebx]
    add  ebx, 4
    jmp  .ctor_loop
.ctors_done:
    jmp _Z5startv
