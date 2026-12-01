# mkfreeOS — Internal Documentation

This folder documents the kernel and OS internals for contributors and reference.

## Index

![mkfreeOS kernel architecture](kernel-architecture.svg)

| Document | Contents |
|---|---|
| [design-philosophy.md](design-philosophy.md) | Design decisions — no fork, no TTY, socketpair, pluggable scheduler, no permissions |
| [arch-adapters.md](arch-adapters.md) | Architecture adapter system — `Arch` struct, all `IArch*` interfaces, x86 bootstrap |
| [memory.md](memory.md) | Memory subsystem — pools, bitmap allocator, virtual layout, kernel malloc |
| [scheduler.md](scheduler.md) | Scheduler, round-robin policy, context switching, SMP |
| [process-lifecycle.md](process-lifecycle.md) | Process and thread creation, ELF loading, zombie reaping |
| [vfs.md](vfs.md) | Virtual filesystem — volume manager, storage stack (IDE → FAT32 → VFS) |
| [ipc-sockets.md](ipc-sockets.md) | IPC message queue and AF_LOCAL socket subsystem |
| [devices-drivers.md](devices-drivers.md) | Device manager pub-sub model, bus enumeration, driver pattern |
| [windowing/](windowing/README.md) | Window server — architecture, transport, wire protocol, shared-memory canvas |
| [syscall-abi.md](syscall-abi.md) | Full syscall ABI — all commands and subcommands |
| [boot-sequence.md](boot-sequence.md) | 5-phase kernel boot, two-mode concurrency, init.elf launch |
| [kernel-object-model.md](kernel-object-model.md) | IDevice, IProcessHandleObject, handle table, queryInterface pattern |
| [creating-a-driver.md](creating-a-driver.md) | Step-by-step driver creation using IDeviceSubscriber |
| [implementing-arch.md](implementing-arch.md) | Porting guide — implement all IArch* interfaces for a new CPU |
| [kernel-services.md](kernel-services.md) | All kernel services, initialization order, two-mode concurrency |
| [device-vfs.md](device-vfs.md) | How devices appear in dev/, IDeviceExport, IProcessHandleProvider |

## High-level architecture

```
┌─────────────────────────────────────────────────────┐
│               GUI Applications                      │
│         notepad · fileExplorer · terminal_w         │
├─────────────────────────────────────────────────────┤
│              Window Server (GUI)                    │
│         mkfree wire protocol over AF_LOCAL          │
├──────────────────────┬──────────────────────────────┤
│  System Utilities    │   User-space Libraries       │
│  shell · cat · ls    │   libc · libgui · libipc     │
├──────────────────────┴──────────────────────────────┤
│                   Syscall ABI                       │
├────────────┬────────────────┬───────────────────────┤
│  Scheduler │    Memory      │   IPC / Sockets       │
│  Process   │    VFS         │   Sync primitives     │
├────────────┴────────────────┴───────────────────────┤
│        Drivers (IDE, PS/2, PCI, Video, RTC)         │
├─────────────────────────────────────────────────────┤
│          Architecture Layer (x86 / x64)             │
│   Arch struct · IArch* contracts · archBootstrap    │
└─────────────────────────────────────────────────────┘
```

## Source layout quick reference

```
src/kernel/
├── architecture/       Arch struct + IArch* contracts + x86/x64 implementations
├── contracts/          Interface headers (IBus, IBusDevice, IMmio, …)
├── core/
│   ├── kernel.cc       Kernel entry point and boot sequence
│   ├── scheduler/      Scheduler + RoundRobinPolicy
│   ├── memory/         VirtualMemory, pools, Malloc, SharedMemory
│   ├── process/        Process, Thread, ElfLoader, WaitManager, SleepManager
│   ├── ipc/            MessageQueueIpc
│   ├── socket/         Socket, SocketManager
│   ├── vfs/            VirtualFileSystem, RootNamespace, VolumeManager
│   ├── sync/           Mutex, Semaphore, SyncService
│   ├── syscall/        SystemCall dispatcher + handlers + ABI headers
│   └── device/         DeviceManager, BusManager, VideoManager, InputManager
├── drivers/            PCI, IDE, PS/2, VGA, Bochs, RTC
├── fs/                 FAT32, ISO 9660
└── libs/               KString, KPath, collections, math
```
