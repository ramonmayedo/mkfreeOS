#ifndef HANDLER_SYSTEM_H
#define HANDLER_SYSTEM_H
#include "../SyscallContext.h"
#include "../../../defines/types.h"
u32 handleSystem(SyscallContext *ctx, u32 p1, u32 p2, u32 p3, u32 p4, u32 p5);
#endif
