# Syscall ABI

**Files:** `src/kernel/core/syscall/abi/`

All syscalls use the same calling convention: `eSystemCall` as the top-level command, plus up to 5 parameters. Many commands use a subcommand in `p1`.

---

## Top-level commands

**File:** `src/kernel/core/syscall/abi/SyscallAbi.h`

```cpp
enum eSystemCall {
    sysConsole       = 1,   // LEGACY — use sysFileSystem for new code
    sysTime          = 2,   // clock_gettime
    sysExclusion     = 3,   // mutex / semaphore
    sysSystem        = 4,   // reset / shutdown
    sysFlushDisk     = 5,   // force FAT flush
    sysGraphics      = 6,   // ioctl on video device
    sysMouse         = 7,   // mouse events
    sysAdminProcess  = 8,   // fork / exec / exit / threads
    sysFileSystem    = 9,   // open / read / write / seek / close
    sysKeyBoard      = 10,  // keyboard events
    sysSharedMemory  = 11,  // shmget / shmat / shmdt
    sysLog           = 12,  // kernel debug log
    sysSocket        = 13,  // AF_LOCAL sockets
};
```

---

## sysAdminProcess — process and thread management

**File:** `src/kernel/core/syscall/abi/AdminProcessAbi.h`

| Subcommand | Value | Description |
|---|---|---|
| `cmpExecV` | 1 | fork + exec — creates a new process from an ELF path |
| `cmpExit` | 2 | exit current process |
| `cmpCreateThread` | 3 | `pthread_create` |
| `cmpKillThread` | 4 | `pthread_cancel` |
| `cmpSleep` | 13 | `sleep(ms)` |
| `cmpExitThread` | 14 | `pthread_exit(retval)` |
| `cmpJoinThread` | 15 | `pthread_join(tid)` |
| `cmpGetThreadId` | 17 | `gettid()` |
| `cmpYieldThread` | 18 | `sched_yield()` |
| `cmpCondWait` | 19 | `pthread_cond_wait` — atomic unlock + block |
| `cmpWaitPid` | 23 | `waitpid(pid)` — block until child exits |

`cmpExecV` accepts an optional `ExecOptions` struct for stdio redirection (pipe support).

---

## sysFileSystem — VFS operations

**File:** `src/kernel/core/syscall/abi/VfsAbi.h`

| Subcommand | Value | Description |
|---|---|---|
| `NEW_FILE` | `0x2` | create new file |
| `OPEN_FILE` | `0x7` | open file, returns fd |
| `READ_FILE` | `0x8` | read from fd |
| `WRITE_FILE` | `0x9` | write to fd |
| `SEEK_CUR_FILE` | `0xA` | seek (SEEK_SET / SEEK_CUR / SEEK_END) |
| `DELETE_FILE` | `0xE` | delete file |

**Open flags:**

| Flag | Meaning |
|---|---|
| `FILE_R` | read-only |
| `FILE_W` | write-only |
| `FILE_RW` | read-write |
| `FILE_CREATE` | create if not exists |
| `FILE_TRUNCATE` | truncate on open |

---

## sysSocket — AF_LOCAL sockets

**File:** `src/kernel/core/syscall/abi/SocketAbi.h`

| Subcommand | Value | Description |
|---|---|---|
| `SOCKET_CREATE` | `0x1` | create socket, returns fd |
| `SOCKET_BIND` | `0x2` | bind to name |
| `SOCKET_LISTEN` | `0x3` | mark as listening |
| `SOCKET_CONNECT` | `0x4` | connect to named socket |
| `SOCKET_ACCEPT` | `0x5` | accept connection (blocking) |
| `SOCKET_SEND` | `0x6` | send bytes |
| `SOCKET_RECV` | `0x7` | receive bytes (blocking) |
| `SOCKET_SHUTDOWN` | `0x8` | half-close |
| `SOCKET_CLOSE` | `0x9` | close socket |

---

## sysSharedMemory — System V IPC

**File:** `src/kernel/core/syscall/abi/SharedMemoryAbi.h`

| Subcommand | Value | Description |
|---|---|---|
| `cmsGetZone` | 1 | `shmget` — get or create SHM region by key |
| `cmsAddZone` | 2 | `shmat` — attach region to process address space |
| `cmsSharedZone` | 3 | `shmdt` — detach region |

---

## sysExclusion — synchronization

**File:** `src/kernel/core/syscall/abi/SemaphoreAbi.h`

| Subcommand | Value | Description |
|---|---|---|
| `cmeNewSemaphore` | 1 | create semaphore |
| `cmeWaitSemaphore` | 2 | `sem_wait` (blocking) |
| `cmeSignalSemaphore` | 3 | `sem_post` |
| `cmeDeleteSemaphore` | 4 | destroy semaphore |
| `cmeNewMutex` | 5 | create mutex |
| `cmeLockMutex` | 6 | `pthread_mutex_lock` |
| `cmeUnlockMutex` | 7 | `pthread_mutex_unlock` |
| `cmeDeleteMutex` | 8 | destroy mutex |

---

## sysTime

**File:** `src/kernel/core/syscall/abi/ClockAbi.h`

| Subcommand | Value | Description |
|---|---|---|
| `cmtGetTimeU32` | 1 | returns current time as `u32` (seconds since boot) |

---

## Syscall dispatch

**File:** `src/kernel/core/syscall/SystemCall.h`

The x86 syscall entry point (`asm_syscall` in assembly) calls `IArchEventHandler::onSyscall()`, which is wired to `AdminProcess::onSyscall()`.

```
onSyscall(cmd, p1, p2, p3, p4, p5)
  switch(cmd):
    sysAdminProcess  → handleAdminProcess(ctx, p1..p5)
    sysFileSystem    → handleFilesystem(ctx, p1..p5)
    sysSocket        → handleSocket(ctx, p1..p5)
    sysSharedMemory  → handleSharedMemory(ctx, p1..p5)
    sysExclusion     → handleExclusion(ctx, p1..p5)
    sysTime          → handleTime(ctx, p1..p5)
    …
```

Each handler unpacks the subcommand from `p1` and dispatches further.

**Files:** `src/kernel/core/syscall/handlers/`
