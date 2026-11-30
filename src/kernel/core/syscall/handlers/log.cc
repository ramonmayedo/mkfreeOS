#include "log.h"
#include "../../score.h"
#include "../../process/AdminProcess.h"
#include "../../process/Process.h"

extern KernelCore core;

u32 handleLog(SyscallContext *ctx, u32 p1, u32 p2, u32 p3, u32 p4, u32 p5) {
    (void) ctx; (void) p3; (void) p4; (void) p5;
    //p1 = puntero a string en userspace. p2 = valor int opcional.
    core.log.printf("[USR pid=%i] %s val=%i/n",
                    core.schedulerService.current()->process->getpid(),
                    (char*) p1, (int) p2);
    return 0;
}
