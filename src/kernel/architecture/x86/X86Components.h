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

#ifndef X86_H
#define X86_H
//-----------includes del x86------------
#include "IntHandler.h"
#include "X86CpuInfo.h"
#include "../intel/Pit8253.h"
#include "../IArchLog.h"
#include "VirtualMemoryX86.h"
#include "X86ThreadContext.h"
#include "X86Cpu.h"
#include "X86Debug.h"
#include "../intel/Atomic.h"
#include "../intel/Io.h"
#include "ModeProtected.h"
#include "../intel/Architecture.h"
#include "../intel/MemoryMapProvider.h"

struct X86Components {
    X86CpuInfo cpu;               //info + MSR + topologia SMP + cpuDevice
    ModeProtected modeProtected;  //Acceso al modo protegido idt y ldt
    IArchLog* log;                //inyectado por kernel.cc; nullptr hasta entonces
    Io port;                      //acceso a los puertos de entrada salida
    IntHandler intHandler;        //acceso al controlador de interrupciones
    Pit8253 pit8253;              //acceso al Timer
    VirtualMemoryX86 virtualMemoryX86;
    Architecture architecture;    //acceso a rutinas dependientes del procesador
    X86Cpu       archCpu;         //impl consolidada IArchCPU (idle + TSS.esp0 + switch_context + factory)
    X86Debug     debug;           //impl IArchDebug (captureRegisters para panic screen en core)
    Atomic       archAtomic;      //impl IArchAtomic (testAndSet/release/relax via LOCK XCHG + PAUSE)
    MemoryMapProvider memoryMap;  //impl IMemoryMapProvider (lee E820 capturado por soloader.asm)
};

//Counter arch-interno para boot-time waits (Lapic AP startup).
extern int x86KernelDelay;

extern "C" {
        int main();  
};

#endif