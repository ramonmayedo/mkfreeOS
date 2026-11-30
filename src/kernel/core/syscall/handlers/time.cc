#include "time.h"
#include "../../score.h"
#include "../abi/ClockAbi.h"

extern KernelCore core;

u32 handleTime(SyscallContext *ctx, u32 p1, u32 p2, u32 p3, u32 p4, u32 p5) {
    (void) ctx; (void) p2; (void) p3; (void) p4; (void) p5;
    switch (p1) {
        case cmtGetTimeU32: return (u32) core.clock.getTimeU32();
        case cmtGetMonotonicMs: {
            //TICKS_PER_SECOND == 1000 (ver Pit8253.h) → 1 tick = 1 ms.
            //Trunca a u32 (wrap ~49 dias). Sin 64-bit div (freestanding
            //no tiene __udivdi3 en libgcc).
            u64 ticks = core.clock.getTicks();
            return (u32) ticks;
        }
        default:            return 0;
    }
}
