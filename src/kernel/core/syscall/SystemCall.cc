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

#include "SystemCall.h"
#include "abi/SyscallAbi.h"
#include "../score.h"
#include "SyscallContext.h"
#include "handlers/console.h"
#include "handlers/time.h"
#include "handlers/filesystem.h"
#include "handlers/adminProcess.h"
#include "handlers/exclusion.h"
#include "handlers/system.h"
#include "handlers/log.h"
#include "handlers/memory.h"
#include "handlers/socket.h"

extern KernelCore core;

SystemCall::SystemCall() {
}

//Dispatcher 1:1 — un handler por syscall. No fall-through, no re-switch sobre
//`number` en el handler (cada handler ya sabe qué syscall sirve).
u32 SystemCall::systemCall(u32 anumber, u32 parameter1, u32 parameter2, u32 parameter3, u32 parameter4, u32 parameter5) {
    Thread  *thread  = core.schedulerService.current();
    SyscallContext ctx { thread->process, thread };
    switch (anumber) {
        case sysConsole:      return handleConsole     (&ctx, parameter1, parameter2, parameter3, parameter4, parameter5);
        case sysTime:         return handleTime        (&ctx, parameter1, parameter2, parameter3, parameter4, parameter5);
        case sysFileSystem:   return handleFilesystem  (&ctx, parameter1, parameter2, parameter3, parameter4, parameter5);
        case sysAdminProcess: return handleAdminProcess(&ctx, parameter1, parameter2, parameter3, parameter4, parameter5);
        case sysExclusion:    return handleExclusion   (&ctx, parameter1, parameter2, parameter3, parameter4, parameter5);
        case sysSystem:       return handleSystem      (&ctx, parameter1, parameter2, parameter3, parameter4, parameter5);
        case sysLog:          return handleLog         (&ctx, parameter1, parameter2, parameter3, parameter4, parameter5);
        case sysSharedMemory: return handleMemory      (&ctx, parameter1, parameter2, parameter3, parameter4, parameter5);
        case sysSocket:       return handleSocket      (&ctx, parameter1, parameter2, parameter3, parameter4, parameter5);
        default:              return 0;
    }
}
