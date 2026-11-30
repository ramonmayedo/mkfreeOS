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

#ifndef ARCH_H
#define ARCH_H

#include "IArchIO.h"
#include "IArchInterrupt.h"
#include "IArchVirtualMemory.h"
#include "IArchCPU.h"
#include "IArchEventHandler.h"
#include "IArchDebug.h"
#include "IArchAtomic.h"
#include "IMemoryMapProvider.h"

//IArchCPU absorbe lo que antes eran 4 interfaces separadas (idle,
//setKernelStack, switchContext, createUserContext). Cada arch nueva
//implementa 1 clase para todo el bloque CPU+threading singleton.
struct Arch {
    IArchIO             *io;
    IArchInterrupt      *interrupt;
    IArchVirtualMemory  *virtualMemory;
    IArchCPU            *cpu;
    IArchEventHandler   *eventHandler;
    IArchDebug          *debug;
    IArchAtomic         *atomic;
    //Proveedor arch-agnostico de memory map fisico. En x86 lee E820 capturado
    //por soloader.asm; en otras arch leera DT/UEFI/etc. Consumido por
    //PhysicalMemoryMap del core en fases posteriores.
    IMemoryMapProvider  *memoryMap;
    Arch() : io(0), interrupt(0), virtualMemory(0), cpu(0), eventHandler(0), debug(0),
             atomic(0), memoryMap(0) {}
};

//Cada arquitectura define esta función en su .cc concreto (arch/<arch>/*.cc).
//Se llama una vez desde start() en core para enlazar arch.* con las
//implementaciones concretas de la arquitectura activa. El linker resuelve al
//arch que esté siendo compilado.
void archBootstrap();

#endif
