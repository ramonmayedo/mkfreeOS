/*Copyright (C) 2019  Ramón Mayedo Morales (mkfreeos@gmail.com)

This program is free software: you can redistribute it and/or modify
it under the terms of the GNU General Public License as published by
the Free Software Foundation, either version 3 of the License, or
(at your option) any later version.

This program is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU General Public License for more details.

You should have received a copy of the GNU General Public License
along with this program.  If not, see <http://www.gnu.org/licenses/>
*/

//i386 syscall (int 0x80) — args en EAX (number), ECX, EDX, EBX, ESI, EDI.
//Extended asm bien formado: constraints declaran inputs/outputs para que el
//compilador cargue los registros CORRECTAMENTE antes del int. El "memory"
//clobber garantiza que buffers de I/O (read/write) reflejen el estado real
//tras el syscall. El "volatile" evita reordenamientos que romperían el ABI.
//
//Version anterior usaba asm(...) separados con "=m" (output) para los inputs,
//lo cual permitia al compilador reordenar libremente y no cargaba los
//registros. Funcionaba por casualidad hasta que cambios de codegen rompieron
//el orden emergente.
#include "../includes/syscall.h"

u32 sysCall_1(u32 anumber, u32 p1) {
    u32 ret;
    asm volatile("int $0x80"
        : "=a"(ret)
        : "a"(anumber), "c"(p1)
        : "memory");
    return ret;
}

u32 sysCall_2(u32 anumber, u32 p1, u32 p2) {
    u32 ret;
    asm volatile("int $0x80"
        : "=a"(ret)
        : "a"(anumber), "c"(p1), "d"(p2)
        : "memory");
    return ret;
}

u32 sysCall_3(u32 anumber, u32 p1, u32 p2, u32 p3) {
    u32 ret;
    asm volatile("int $0x80"
        : "=a"(ret)
        : "a"(anumber), "c"(p1), "d"(p2), "b"(p3)
        : "memory");
    return ret;
}

u32 sysCall_4(u32 anumber, u32 p1, u32 p2, u32 p3, u32 p4) {
    u32 ret;
    asm volatile("int $0x80"
        : "=a"(ret)
        : "a"(anumber), "c"(p1), "d"(p2), "b"(p3), "S"(p4)
        : "memory");
    return ret;
}

u32 sysCall_5(u32 anumber, u32 p1, u32 p2, u32 p3, u32 p4, u32 p5) {
    u32 ret;
    asm volatile("int $0x80"
        : "=a"(ret)
        : "a"(anumber), "c"(p1), "d"(p2), "b"(p3), "S"(p4), "D"(p5)
        : "memory");
    return ret;
}
