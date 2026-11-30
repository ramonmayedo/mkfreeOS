#ifndef X64_H
#define X64_H
#include "IntHandler.h"
#include "X64CpuInfo.h"
#include "../intel/Pit8253.h"
#include "../IArchLog.h"
#include "VirtualMemoryX64.h"
#include "X64ThreadContext.h"
#include "X64Cpu.h"
#include "X64Debug.h"
#include "../intel/Atomic.h"
#include "../intel/Io.h"
#include "ModeProtected.h"
#include "../intel/Architecture.h"
#include "../intel/MemoryMapProvider.h"

struct X64Components {
    X64CpuInfo cpu;              //info + MSR + topologia SMP + cpuDevice
    ModeProtected modeProtected; //GDT/IDT 64-bit
    IArchLog* log;               //inyectado por kernel.cc; nullptr hasta entonces
    Io port;                     //puertos de E/S
    IntHandler intHandler;       //controlador de interrupciones
    Pit8253 pit8253;             //PIT 8253 timer
    VirtualMemoryX64 virtualMemoryX64;
    Architecture architecture;   //reset/shutdown dependientes del procesador
    X64Cpu    archCpu;           //impl IArchCPU (idle, TSS.rsp0, switch_context, factory)
    X64Debug  debug;             //impl IArchDebug (captureRegisters)
    Atomic    archAtomic;        //impl IArchAtomic (testAndSet/release/relax)
    MemoryMapProvider memoryMap; //impl IMemoryMapProvider (E820 de soloader.asm)
};

//Counter arch-interno para boot-time waits (Lapic AP startup). Decrementado
//por c_int_timer/c_lapic_timer.
extern int x64KernelDelay;

extern "C" {
    int main();
};

#endif
