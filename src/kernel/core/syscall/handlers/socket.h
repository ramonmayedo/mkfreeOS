#ifndef HANDLER_SOCKET_H
#define HANDLER_SOCKET_H
#include "../../../defines/types.h"
#include "../SyscallContext.h"

u32 handleSocket(SyscallContext *ctx, u32 p1, u32 p2, u32 p3, u32 p4, u32 p5);

#endif
