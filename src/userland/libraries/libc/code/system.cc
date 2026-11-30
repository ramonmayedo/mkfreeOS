#include "../includes/system.h"
#include "../includes/syscall.h"

enum commandSystem { cmsReset = 1, cmsShutDown = 2 };

int reboot()   { return sysCall_1(sysSystem, cmsReset);    }
int shutdown() { return sysCall_1(sysSystem, cmsShutDown); }
