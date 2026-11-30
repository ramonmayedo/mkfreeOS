#include "console.h"
#include "../../score.h"

extern KernelCore core;

u32 handleConsole(SyscallContext *ctx, u32 p1, u32 p2, u32 p3, u32 p4, u32 p5) {
    (void) ctx; (void) p4; (void) p5;
    return core.console.command(p1, p2, p3);
}
