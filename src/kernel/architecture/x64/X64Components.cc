#include "X64Components.h"

#include "../arch.h"
#include "../intel/Ioapic.h"
#include "../../core/score.h"
#include "../../core/KernelState.h"

Maps maps;
int  x64KernelDelay = 0;
X64Components x64;
KernelCore    core;
extern Arch   arch;

extern "C" void __cxa_pure_virtual() { for(;;); }

void archBootstrap() {
    arch.io            = &x64.port;
    arch.interrupt     = &x64.intHandler;
    arch.virtualMemory = &x64.virtualMemoryX64;
    arch.cpu           = &x64.archCpu;
    arch.debug         = &x64.debug;
    arch.atomic        = &x64.archAtomic;
    arch.memoryMap     = &x64.memoryMap;
    x64.log            = &core.log;

    PhysicalMemoryRegion regs[64];
    u32 cnt = 0;
    if (arch.memoryMap->getMemoryMap(regs, 64, &cnt)) {
        core.log.printf("[E820] %i regions found: /n", (int) cnt);
        for (u32 i = 0; i < cnt; i++) {
            core.log.printf("  [%i] base=%h len=%h type=%i /n", (int) i,
                            (u32) regs[i].base, (u32) regs[i].length, (int) regs[i].type);
        }
    } else {
        core.log.printf("[E820] not available (buffer at 0x2000 empty/corrupt) /n");
    }
}
