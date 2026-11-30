#ifndef STDARG_H
#define STDARG_H

//Wrappers de los builtins de GCC — freestanding-safe, no requieren libc.
//Reemplaza los antiguos asm("movl %%ebp,%0") que se rompen con -O2 o
//-fomit-frame-pointer. GCC genera el codigo correcto para cada ABI.

typedef __builtin_va_list va_list;

#define va_start(ap, last) __builtin_va_start(ap, last)
#define va_arg(ap, type)   __builtin_va_arg(ap, type)
#define va_end(ap)         __builtin_va_end(ap)
#define va_copy(dst, src)  __builtin_va_copy(dst, src)

#endif
