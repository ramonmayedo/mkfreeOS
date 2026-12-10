# mkfreeOS

A hobby operating system kernel for x86/x64, written from scratch in C++ and assembly.

![mkfreeOS](src/meta/term1.png)

mkfreeOS is a bare-metal OS built without relying on any existing OS or standard library. It includes a custom bootloader, a preemptive kernel with virtual memory and SMP support, a FAT-based filesystem, a socket-based IPC layer, and a GUI window server with real applications running in user space. The project is under active development.

## Origin

This project is a continuation and full rewrite of [mkfreeOS1](https://github.com/ramonmayedo/mkfreeOS1).

## Features

- **Architectures** — x86 (32-bit) and x64 (64-bit)
- **Bootloader** — 512-byte real-mode boot sector + secondary loader, hand-written in NASM assembly
- **Virtual memory** — page tables, kernel/user space separation, per-process address spaces
- **ELF loader** — loads and executes ELF binaries in user processes
- **Preemptive multithreading** — round-robin scheduler with thread/process management
- **SMP** — symmetric multi-processing via LAPIC/IOAPIC
- **IPC** — inter-process communication over AF_LOCAL sockets
- **VFS + FAT** — virtual filesystem abstraction with FAT filesystem support
- **Block device stack** — IDE/ATA driver with block caching
- **Device drivers** — PS/2 keyboard and mouse, RTC, PCI bus, VGA/Bochs video
- **CPU-based graphics** — software renderer for the framebuffer
- **Window server** — socket-based GUI protocol; client/server window management
- **GUI applications** — notepad, file explorer, terminal, debug viewer
- **Userland** — 20+ POSIX-inspired utilities: `shell`, `cat`, `ls`, `grep`, `cp`, `mv`, `rm`, `mkdir`, `ps`, `kill`, `hexdump`, and more
- **Freestanding libc** — minimal C runtime with no kernel dependency

## Architecture

```
┌─────────────────────────────────────────────┐
│              GUI Applications               │  notepad, fileExplorer, terminal_w
├─────────────────────────────────────────────┤
│             Window Server (GUI)             │  event loop, shared memory, video out
├─────────────────────────────────────────────┤
│          System Utilities (userland)        │  shell, init, cat, ls, grep, ...
├──────────────────┬──────────────────────────┤
│  libgui / libipc │        libc              │  user-space libraries
├──────────────────┴──────────────────────────┤
│                 Syscall ABI                 │  kernel↔userspace boundary
├────────────┬────────────┬───────────────────┤
│  Scheduler │   Memory   │   IPC / Sockets   │
│  Process   │   VFS      │   Sync primitives │  kernel core
├────────────┴────────────┴───────────────────┤
│      Drivers (IDE, PS/2, PCI, Video, RTC)   │
├─────────────────────────────────────────────┤
│          Architecture (x86 / x64)           │  interrupts, paging, SMP, context switch
├─────────────────────────────────────────────┤
│            Bootloader (NASM)                │  real mode → protected/long mode
└─────────────────────────────────────────────┘
              Hardware / QEMU / Bochs
```

## Disk layout design

mkfreeOS uses two separate disk images by design:

```
Disk 0 — boot.img (raw, 1.5 MB)        Disk 1 — disk.img (FAT filesystem)
┌──────────────────────────┐            ┌──────────────────────────┐
│ Sector 0–1  : bootloader │            │ /bin/        GUI apps    │
│ Sector 2–55 : soloader   │            │ /system/bin/ utilities   │
│ Sector 56+  : kernel.bin │            │ /system/fonts/           │
└──────────────────────────┘            │ /system/cursors/         │
                                        │ /system/keyboard/        │
                                        └──────────────────────────┘
```

**Why two disks?**

When building an OS from zero, the first challenge is loading your own kernel before any filesystem driver exists. The simplest and most instructive solution is to place the kernel at a fixed, known offset on the disk and read it with raw sector I/O — no filesystem, no parsing, no abstractions. That is what `boot.img` is: a hand-assembled binary where every byte has a predetermined position. The bootloader finds the kernel the same way a BIOS finds the boot sector: by sector number, not by name.

Once the kernel is running and the IDE driver is up, a real filesystem becomes practical. `disk.img` is a standard FAT volume that the kernel mounts as the root filesystem. All userland binaries, fonts, keyboard layouts, and assets live here, manageable with standard tools (`mtools`, `mkdosfs`) without touching the boot chain.

This split reflects a fundamental principle in low-level systems work: **keep boot-time simple and explicit**. The boot path has to work before anything else does, so it must depend on as little as possible. By isolating it in a raw image, the boot chain never touches the filesystem code — if the FAT driver has a bug, the kernel still loads. The two disks also map naturally to the two phases of execution: loading (raw, sector-addressed) and running (filesystem, name-addressed).

## Future direction — AI-driven policy modules

The contract-based architecture opens an interesting direction beyond
hardware portability. Because kernel policies (scheduling, memory reclaim,
I/O prioritization) are expressed as pure virtual interfaces rather than
hard-coded algorithms, they are hot-swappable at runtime.

The scheduler exposes `ISchedulerPolicy` — an interface that receives
per-thread lifecycle events (`onCreate`, `onActivate`, `onTick`). An AI
module implementing this interface could observe thread behavior across
activations and make preemption decisions without touching the scheduler
infrastructure. Similarly, `IArchVirtualMemory::walkAddressSpace()` exposes
page table traversal via a visitor — a monitoring module could inspect
memory access patterns non-invasively.

The long-term goal is to allow an AI agent running in a privileged
user-space process to plug into these interfaces over a shared memory
channel and influence kernel policy at runtime — without being part of
the kernel itself. The interface boundaries are already in the right
places; the runtime bridge is the next step.

## Repository layout

```
src/
├── bootloader/     real-mode boot sector and secondary loader (x86, x64)
├── kernel/         kernel source: arch, core, drivers, fs, graphics, libs
├── userland/       libc, libgui, libipc, system utilities, GUI applications
├── windowing/      window protocol definitions, transport, server core
├── imagebuilder/   disk image builder (produces disk.img)
├── isokernel/      ISO 9660 El Torito support
├── cmake/          toolchain files and build helpers
├── root/           runtime filesystem mirror — deployed to disk.img
└── tools/          development tools
```

## Try it (no build required)

A pre-built release is included in `src/release/`. You only need QEMU installed.

Download the latest release zip from the [Releases](../../releases) page, extract it, and run `run-qemu.bat`. You only need QEMU installed.

The two disk images in the release are:

| File | Contents |
|---|---|
| `boot.img` | Raw 1.5 MB bootable disk — MBR boot sector + secondary loader (soloader) + `kernel.bin` embedded at sector 56, produced by NASM |
| `disk.img` | FAT filesystem — userland ELFs, fonts, keyboard layouts, cursors |

The boot sequence: BIOS → boot sector (`boot.img` sectors 0–1) → soloader (`boot.img` sectors 2–55) → loads `kernel.bin` from raw sectors of `boot.img` (sector 56+) → kernel mounts `disk.img` as the root filesystem.

---

## Prerequisites

| Tool | Version | Notes |
|---|---|---|
| **CMake** | ≥ 3.20 | |
| **Ninja** | any | |
| **x86_64-elf-gcc / g++ / ld / objcopy** | any | freestanding cross-compiler |
| **NASM** | any | |
| **mtools** | any | required for `deploy`; on Windows install inside WSL |

- **Linux / macOS** — install all tools natively via the package manager.
- **Windows** — use WSL. The build system calls `wsl mcopy ...` automatically for the deploy step. Install `mtools` inside WSL with `sudo apt install mtools`.

Toolchain paths are resolved by `src/cmake/toolchain-x86.cmake`. Adjust there if the cross-compiler is in a non-standard location.

## Build

All commands run from `src/`.

**1. Configure** (once per preset):

```
cmake --preset x86-debug
```

On Linux/macOS, disable the WSL prefix so `mcopy` runs natively:

```
cmake --preset x86-debug -DDEPLOY_WSL_PREFIX=""
```

Available presets: `x86-debug`, `x86-release`, `x64-debug`, `x64-release`.  
Run `cmake --list-presets` to see all options.

**2. Build and deploy** (from `build/x86-debug/`):

| Command | Effect |
|---|---|
| `ninja mkfreeos_all` | Compile kernel + userland + GUI; mirror artifacts to `src/root/` |
| `ninja deploy` | Copy `src/root/` → `disk.img` (incremental via mcopy) |
| `ninja mkfreeos_all deploy` | Build + deploy in one step |
| `ninja <name>_raw` | Recompile a single ELF (e.g. `ninja cat_raw`) |
| `ninja -v deploy` | Show exact `mcopy` commands (debug) |

Equivalent portable commands from `src/`:

```
cmake --build --preset x86-debug --target mkfreeos_all
cmake --build --preset x86-debug --target deploy
```

After a successful build, `src/root/` mirrors the FAT filesystem:

```
src/root/
├── kernel.bin
├── bin/           GUI apps: server, notepad, fileExplorer, terminal_w, scrolltest
└── system/
    ├── bin/       system binaries: init, shell, cat, ls, mv, cp, rm, ...
    ├── fonts/     *.fnt
    ├── keyboard/layouts/  *.klm
    └── cursors/   *.png
```

## Run

### QEMU (Windows)

```
src\run-qemu.bat
```

This launches `qemu-system-x86_64` with 2 CPUs, 512 MB RAM, the disk image on the IDE bus, and log output to `qemu.log`, `serial.log`, and `debugcon.log`.

### QEMU (Linux / macOS)

```
qemu-system-x86_64 \
    -accel tcg -machine pc,smm=off -cpu qemu64 \
    -smp cpus=2,cores=2 -m 512M \
    -drive file=src/build/x86-debug/imagebuilder/x86/disk.img,format=raw,if=ide,index=0,media=disk \
    -drive file=src/disk.img,format=raw,if=ide,index=1,media=disk \
    -boot order=c -vga std -no-reboot -no-shutdown \
    -serial file:serial.log -debugcon file:debugcon.log \
    -d cpu_reset,guest_errors -D qemu.log -monitor stdio
```

### Bochs

Open `src/bochsrc.bxrc` (x86) or `src/bochsrc_x64.bxrc` (x64) in Bochs. The config points to the same `disk.img` paths.

## Troubleshooting

- **`ninja deploy` → "no work to do"** — nothing changed; that is correct. To force a full redeploy: `rm -rf build/x86-debug/.deploy-stamps/`
- **Windows without WSL** — `deploy` will fail; install WSL and run `sudo apt install mtools` inside it.
- **External changes to `disk.img`** — the deploy step only tracks changes made through the local mirror; it will not detect manual edits to the disk image.

## License

GNU General Public License v3 — see [LICENSE](LICENSE).
