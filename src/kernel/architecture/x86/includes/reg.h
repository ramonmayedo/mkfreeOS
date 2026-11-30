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

#ifndef REG_H
#define REG_H
#include "../../../defines/types.h"

//Snapshot de registros x86 usado por X86ThreadContext (regs field). Accedido
//por nombre — todos los campos son u32 alineados, no requiere packed.
struct RegX86 {
    u32 eax, ecx, edx, ebx;
    u32 esp, ebp, esi, edi;
    u32 eip, eflags;
    u32 cs, ss, ds, es, fs, gs;
};

//Layout inicial en el top de la kernel stack para el primer activation de un
//thread. Los campos estan en orden DE POP: primero _switch_context, luego
//_thread_start_asm (segmentos + popad), finalmente iret consume el frame
//CPL0->CPL3. Equivalente funcional a lo que _asm_restore hace en la ruta vieja.
struct KernelStackTop {
    //Frame que popea _switch_context (popfd + pop ebx/esi/edi/ebp + ret)
    u32 savedEflags;
    u32 savedEbx;
    u32 savedEsi;
    u32 savedEdi;
    u32 savedEbp;
    u32 retAddress;      //= &thread_start_asm
    //Segmentos user (popeados por _thread_start_asm: pop gs/fs/es/ds)
    //Orden alineado con _asm_restore: gs primero (lowest addr) -> ds
    u32 userGs;
    u32 userFs;
    u32 userEs;
    u32 userDs;
    //Regs generales (popeados con popad: EDI/ESI/EBP/ESP(dsc)/EBX/EDX/ECX/EAX)
    u32 userEdi;
    u32 userEsi;
    u32 userEbp;
    u32 userEspDummy;    //popad descarta este valor
    u32 userEbx;
    u32 userEdx;
    u32 userEcx;
    u32 userEax;
    //Frame iret CPL0->CPL3 (popeado por iret)
    u32 userEip;
    u32 userCs;
    u32 userEflags;
    u32 userEsp;
    u32 userSs;
} __attribute__((packed));

#endif

