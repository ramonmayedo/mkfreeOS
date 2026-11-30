#include "system.h"
#include "../../score.h"
#include "../abi/SyscallAbi.h"
#include "../../../architecture/arch.h"

extern KernelCore core;
extern Arch  arch;

u32 handleSystem(SyscallContext *ctx, u32 p1, u32 p2, u32 p3, u32 p4, u32 p5) {
    (void) ctx; (void) p2; (void) p3; (void) p4; (void) p5;
    if (p1 == cmsReset) {
        core.blockManager.sync();
        arch.cpu->reset();
    } else if (p1 == cmsShutDown) {
        core.blockManager.sync();
        arch.cpu->shutDown();
    }
    return 0;
}
