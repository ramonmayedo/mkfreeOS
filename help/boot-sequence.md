# Boot Sequence

**File:** `src/kernel/core/kernel.cc`

The kernel boots in five phases. Phases 1–4 run synchronously on the BSP (Bootstrap Processor). Phase 5 runs as an async kernel task after the scheduler is active.

---

## Phase 1 — Architecture and memory

```
archBootstrap()                     // wire Arch struct to x86 implementations
arch.cpu->initialize()              // GDT, protected mode (TSS, IDT not yet active)
virtualMemory->initialize()         // paging: page tables, CR3, physical bitmap
kernelMemory->initialize()          // kernel page pool, heap, DMA pool
processMemory->initialize()         // process memory manager
arch.cpu->initializeTimer()         // PIT8253 configured (not yet triggering IRQs)
```

At this point paging is active and kernel `malloc()` works. Interrupts are still disabled.

---

## Phase 2 — Device enumeration

```
deviceManager.initialize()
videoManager.initialize()
inputManager.initialize()
blockManager.initialize()
busManager.initialize(&deviceManager)
arch.cpu->initializeSMP()           // detect and start Application Processors
storageManager.initialize()
installDrivers(&deviceManager)      // subscribe all drivers to DeviceManager
installPlatformDevices(&deviceManager) // publish CPU, PCI bus, IDE, VGA, RTC
busManager.scanBuses()              // PCI.scan() → IDE.scan() → full driver chain fires
```

After `scanBuses()`, if a FAT32 volume is present on the IDE disk, it is already mounted as `a/` in the VFS.

---

## Phase 3 — Filesystem and namespaces

```
fileSystem.initialize()             // RootNamespace setup
deviceNamespace.initialize()        // "dev/" synthetic mount
processNamespace.initialize()       // "proc/" synthetic mount
sysNamespace.initialize()           // "sys/" synthetic mount
kernelServices.init(&clock)         // ITimeProvider
```

---

## Phase 4 — Process management and scheduler

```
adminProcess.initialize()
  ├─ ThreadManager, ProcessManager
  ├─ WaitManager, SleepManager
  ├─ RoundRobinPolicy, Scheduler
  ├─ ThreadService, SyncService, IpcService, SocketManager
  └─ register timer IRQ handler (SleepManager + Scheduler tick)

arch.eventHandler = &adminProcess   // wire exception/syscall handler

arch.interrupt->initialize()        // IDT loaded — interrupts active from here

arch.cpu->initializeCPUs()          // AP CPUs fully initialized

virtualMemory->enableConcurrency()  // SpinlockIrq active on all allocators
kernelMemory->enableConcurrency()
deviceManager->enableConcurrency()

arch.cpu->startKernel()             // load TSS (ltr), APs begin scheduling
                                    // → creates boot_finalize as kernel task
                                    // → BSP enters scheduler loop
```

---

## Phase 5 — boot_finalize (async kernel task)

Runs as a scheduled kernel thread after the scheduler is active.

```
storageManager.start()              // async MBR/partition probes (may trigger DMA IRQs)

retry up to 3 seconds:
  if selectVolume('a') succeeds:    // FAT32 volume mounted and ready
    fd = openAsHandle("a/system/bin/init.elf", FILE_R)
    builder = ElfImageBuilder(fd, 0, nullptr)
    createProcess(&builder, priorityVeryLow)  // spawn init (PID 1)
    killCurrentThread()             // boot_finalize task exits
  else:
    sleep(100ms), retry
```

If `init.elf` is not found after 3 seconds, the kernel logs an error and halts.

---

## Two-mode concurrency

Used by `VirtualMemory`, `KernelMemoryManager`, `DeviceManager`, `SharedMemoryManager`, and `Malloc`.

```
Phase 1–3 (single-threaded, no IRQs):
  _concurrent = false → no locks, direct access

Phase 4 (after arch.interrupt->initialize()):
  enableConcurrency() → _concurrent = true → SpinlockIrq on every mutation
```

This avoids all locking overhead during the sequential boot path while ensuring full SMP safety once the scheduler and IRQs are active.

---

## Summary timeline

```
Power on
  → soloader.asm: protected mode, E820 map at 0x2000
  → kernel entry: archBootstrap()
  ─── Phase 1: paging + heap active ───────────────────────
  ─── Phase 2: drivers subscribed, buses scanned ──────────
  ─── Phase 3: VFS namespaces ready ───────────────────────
  ─── Phase 4: IRQs active, scheduler running ─────────────
  ─── Phase 5 (async): init.elf loaded → PID 1 running ────
  → init spawns shell and GUI server
```
