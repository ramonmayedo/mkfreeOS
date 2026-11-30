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

#include "X86Debug.h"

//Capture layout (indices en registers[]):
//  0=EAX 1=EBX 2=ECX 3=EDX 4=ESI 5=EDI 6=EBP 7=CR0 8=CR2 9=CR3
//IP=EIP (call+pop trick) SP=ESP FLAGS=EFLAGS.
//Slots 10-15 reservados (0 en x86 32-bit; podrian usarse en x86_64 para R8..R15).
void X86Debug::captureRegisters(RegisterDump& dump) {
    u32 eax, ebx, ecx, edx, esi, edi, ebp, esp;
    u32 eip, eflags;
    u32 cr0, cr2, cr3;
    asm volatile("mov %%eax, %0"      : "=r"(eax));
    asm volatile("mov %%ebx, %0"      : "=r"(ebx));
    asm volatile("mov %%ecx, %0"      : "=r"(ecx));
    asm volatile("mov %%edx, %0"      : "=r"(edx));
    asm volatile("mov %%esi, %0"      : "=r"(esi));
    asm volatile("mov %%edi, %0"      : "=r"(edi));
    asm volatile("mov %%ebp, %0"      : "=r"(ebp));
    asm volatile("mov %%esp, %0"      : "=r"(esp));
    asm volatile("call 1f\n1: pop %0" : "=r"(eip));
    asm volatile("pushfl\npop %0"     : "=r"(eflags));
    asm volatile("mov %%cr0, %0"      : "=r"(cr0));
    asm volatile("mov %%cr2, %0"      : "=r"(cr2));
    asm volatile("mov %%cr3, %0"      : "=r"(cr3));

    dump.ip           = eip;
    dump.sp           = esp;
    dump.flags        = eflags;
    dump.registers[0] = eax;
    dump.registers[1] = ebx;
    dump.registers[2] = ecx;
    dump.registers[3] = edx;
    dump.registers[4] = esi;
    dump.registers[5] = edi;
    dump.registers[6] = ebp;
    dump.registers[7] = cr0;
    dump.registers[8] = cr2;
    dump.registers[9] = cr3;
    for (int i = 10; i < 16; i++) dump.registers[i] = 0;
}
