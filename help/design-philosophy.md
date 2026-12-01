# Design Philosophy

mkfreeOS makes several deliberate departures from traditional Unix design. This document explains the reasoning behind each decision.

---

## No fork() — spawn-only process creation

Traditional Unix creates processes with `fork()`, which duplicates the entire parent address space and relies on copy-on-write to amortize the cost. mkfreeOS has no `fork()` syscall and no copy-on-write.

Every process is built from scratch via `cmpExecV`:

```cpp
// AdminProcessAbi.h — the only process-creation command
enum commandAdminProcess {
    cmpExecV         = 1,  // open ELF path → new address space → new thread
    cmpExit          = 2,
    cmpCreateThread  = 3,
    // … no cmpFork
};
```

`cmpExecV` does exactly what POSIX `execve()` does after a `fork()`, but without the intermediate clone:

```
cmpExecV("a/system/bin/cat", argv, ExecOptions)
  → open ELF as handle
    → ElfImageBuilder::build()
        → new address space
        → map ELF segments
        → build user stack with argv
        → createProcess() → new Thread → scheduler enqueues it
```

**Stdio redirection without fork:** `ExecOptions` lets the caller pass explicit fd numbers for stdin, stdout, and stderr of the new process. The libc extension `execv_io()` wraps this:

```cpp
// unistd.h — mkfreeOS extension
int execv_io(const char* path, char* const argv[], int fdIn, int fdOut);
```

The shell receives a socket pair from the terminal, then passes those fds to every child it spawns:

```
terminal creates socketpair(fd[0], fd[1])
  → execv_io("shell", argv, fd[0], fd[1])
      → shell's stdin = fd[0], stdout = fd[1]
          → execv_io("cat", argv, 0, 1)   // pass same fds down
              → cat reads/writes the same socket pair
```

**Why:** `fork()` requires copy-on-write page tables, a parent state snapshot, and careful handling of file descriptors and memory mappings at the moment of the split. For a bare-metal hobby OS this is a large, fragile surface. Spawn-only keeps process creation as a single linear flow with explicit inputs.

---

## No TTY — socket-backed terminal I/O

There is no TTY subsystem, no PTY master/slave pair, and no line discipline in mkfreeOS.

The kernel's `ConsoleObject` is a thin handle wrapper over an `IConsole` interface — it outputs to the framebuffer text console during early boot and debugging:

```cpp
class ConsoleObject : public IProcessHandleObject {
    int write(const u8* buf, u32 len) override { return console->write(buf, len); }
    int ioctl(u32 cmd, void* arg)     override { return console->command(cmd, arg); }
};
```

For the interactive terminal (`terminal_w`), I/O is handled entirely by an AF_LOCAL `socketpair`:

```
terminal_w creates socketpair(termFd, shellFd)
  → execv_io("shell", argv, shellFd, shellFd)
  → terminal_w reads from termFd (shell output) → renders in window
  → keyboard events → terminal_w writes to termFd → shell reads
```

There is no kernel involvement in this I/O path beyond the socket `send()`/`recv()` syscalls. The terminal is a GUI window that happens to have a socket wired to a shell process. No TTY ioctls, no line discipline, no signal delivery via terminal.

**Why:** TTY is one of the most historically entangled subsystems in Unix kernels. Signals, session groups, controlling terminals, job control — all tightly coupled. For a system without POSIX process groups, dropping TTY entirely removes a large category of coupling with no loss of functionality for the actual use cases (interactive shell in a window, piped commands).

---

## socketpair instead of pipe()

There is no `pipe()` syscall. When two processes need a unidirectional or bidirectional channel, they use `socketpair()`:

```cpp
// sys/socket.h
int socketpair(int domain, int type, int protocol, int sv[2]);
// domain/type/protocol are accepted for POSIX compatibility but ignored;
// kernel always creates AF_LOCAL / SOCK_STREAM
```

The kernel `socketpair()` creates two connected `Socket` objects and places each end in the calling process's handle table. The caller passes one fd to a child via `execv_io()`.

**Why:** `pipe()` would require a separate kernel object type, a separate buffer implementation, and separate syscall handlers — for functionality that `socketpair()` already provides. Keeping one bidirectional socket primitive instead of an asymmetric pipe reduces the syscall surface and the number of object types to maintain.

---

## Sockets as the universal service bus

AF_LOCAL sockets are the primary mechanism for all inter-process communication in userspace. Services announce themselves by binding to a name under `svc/`:

| Service | Socket name |
|---|---|
| Window server | `/svc/windowserver` |
| Shell ↔ terminal I/O | `socketpair` (unnamed) |

The window server is a plain userspace process that listens on `/svc/windowserver`. Any process that wants a window connects to that name and speaks the `mkfree_msg` wire protocol over the socket:

```cpp
// GClient.cpp — composition root
LocalClientTransport("/svc/windowserver")
SystemVClientShmService()
PosixClientRuntime()
```

The transport is a pluggable abstraction. `LocalClientTransport` is the current implementation; substituting a network transport would require no changes to the protocol or drawing code.

The window canvas itself is shared memory (System V `shmget`/`shmat`), not transferred over the socket. The socket carries commands and events; pixels travel through the SHM mapping:

```
Client writes ARGB pixels → slot[front] in SHM region
Server composites from slot[front]
Resize: client writes to slot[1-front] → WINDOW_SWAP_BUFFER → server flips front
```

**Why:** Sockets give services a stable, nameable address without requiring the kernel to know anything about the protocol. The kernel only knows about AF_LOCAL byte streams; every protocol (window management, clipboard, debug subscription) is built on top in userspace. This keeps the kernel–userspace boundary clean.

---

## Pluggable scheduler policy

The scheduler does not contain a scheduling algorithm. It delegates every policy decision to `ISchedulerPolicy`:

```cpp
class ISchedulerPolicy {
public:
    virtual void onCreate    (Thread* t)                 = 0;
    virtual void onActivate  (Thread* t)                 = 0;
    virtual void onDeactivate(Thread* t, u32 consumed)   = 0;
    virtual void onTick      (Thread* t, u32 elapsed)    = 0;
};
```

The current implementation is `RoundRobinPolicy` with an EMA-adaptive quantum. Because the policy is a pure virtual interface, it can be replaced at initialization time — or, as described in the README, potentially driven by a privileged userspace agent over shared memory.

---

## No capability or permission system

mkfreeOS has no ACL, no capability bits, and no sandboxing between user processes. Access control is by file descriptor: if a process holds a valid fd, it can use the resource. No checks beyond that.

This is a deliberate simplification for a single-user hobby OS. Adding a permission layer is straightforward once the fd-based object model is in place — a permission check in `ProcessHandleTable::add()` or `DeviceNamespace::open()` would not require changes anywhere else.

---

## Summary

| Traditional Unix | mkfreeOS |
|---|---|
| `fork()` + `exec()` | `execV()` only — spawn from scratch |
| TTY / PTY / line discipline | `socketpair` wired to a window |
| `pipe()` for unidirectional channels | `socketpair()` for all channels |
| In-kernel IPC (signals, SysV msg) | AF_LOCAL sockets for all services |
| Scheduler policy baked in | `ISchedulerPolicy` interface — swappable |
| Capability / permission system | None — fd ownership is the only gate |
