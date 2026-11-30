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

#include "X86Components.h"

#include "../arch.h"
#include "../intel/Ioapic.h"
#include "../../core/score.h"       //KernelCore (definicion global core + core.log)
#include "../../core/KernelState.h" //Maps


//Mapa de memoria del kernel se almacena toda la informacion respecto a la arquitectura
Maps maps;
//Counter arch-interno para boot-time waits (Lapic AP startup). Decrementado por
//c_int_timer/c_lapic_timer. Owned por x86, cero dependencia a core.
int x86KernelDelay = 0;
//Clases globales para uso del kernel (Para arquitectura x86, 32bit)
X86Components x86;
//Clases globales para uso del kernel (Para todas la arquitecturas)
KernelCore core;
//Instancia neutral definida en architecture/arch.cc — enlazada abajo en archBootstrap()
extern Arch arch;

//Stub requerido por el compilador si linkea una virtual pura sin override.
extern "C" void __cxa_pure_virtual() { for(;;); }

//start() vive ahora en core/kernel.cc — es core quien dicta la secuencia de arranque.
//Las llamadas x86.* concretas dentro de start() se migran a arch.* a medida que
//cada primitiva (IO, cpu, virtualMemory, ...) tenga su interfaz neutral.

//Enlaza la implementación concreta x86 de las interfaces arch a la struct
//neutral. `archCpu` cubre CPU + threading singleton (idle, setKernelStack,
//switchContext, createUserContext).
void archBootstrap() {
    arch.io            = &x86.port;
    arch.interrupt     = &x86.intHandler;
    arch.virtualMemory = &x86.virtualMemoryX86;
    arch.cpu           = &x86.archCpu;
    arch.debug         = &x86.debug;
    arch.atomic        = &x86.archAtomic;
    arch.memoryMap     = &x86.memoryMap;
    x86.log            = &core.log;   //IArchLog inyectado — modulos x86 pueden loguear desde aqui
    //arch.io se fija arriba; Pic8259/Pit8253/Architecture en intel/ lo usan via arch.io

    //Diagnostico Fase 2: validar que la tabla E820 capturada por soloader.asm
    //llega intacta al kernel y la traduccion arch-agnostica es correcta.
    //Se elimina cuando PhysicalMemoryMap (Fase 3) la consuma en produccion.
    PhysicalMemoryRegion regs[64];
    u32 cnt = 0;
    if (arch.memoryMap->getMemoryMap(regs, 64, &cnt)) {
        core.log.printf("[E820] %i regions found: /n", (int) cnt);
        for (u32 i = 0; i < cnt; i++) {
            //Solo low 32 bits — en x86-32 no manejamos memoria > 4 GB.
            core.log.printf("  [%i] base=%h len=%h type=%i /n", (int) i,
                            (u32) regs[i].base, (u32) regs[i].length, (int) regs[i].type);
        }
    } else {
        core.log.printf("[E820] not available (buffer at 0x2000 empty/corrupt) /n");
    }
}