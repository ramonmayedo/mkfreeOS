# Kernel Services

The kernel initializes a fixed set of services during boot. Each service is a concrete C++ object owned by `KernelCore` (the global `core` struct). Services are initialized in dependency order and are available to all kernel code as globals after boot.

---

## Service map

```
KernelCore (global `core`)
  ├─ log                 IArchLog       — serial/debugcon output
  ├─ clock               RtcClock       — ITimeProvider
  ├─ kernelServices      KernelServices — ITimeProvider wrapper for userspace
  │
  ├─ deviceManager       DeviceManager  — publish/subscribe device registry
  ├─ videoManager        VideoManager   — IDeviceSubscriber → primary video device
  ├─ inputManager        InputManager   — IDeviceSubscriber → keyboard/mouse events
  ├─ blockManager        BlockManager   — IDeviceSubscriber → block cache layer
  ├─ busManager          BusManager     — IDeviceSubscriber → discovers IBus (PCI)
  ├─ storageManager      StorageManager — partition + volume layer (FAT32 → VFS)
  │
  ├─ fileSystem          VirtualFileSystem  — root VFS
  ├─ deviceNamespace     DeviceNamespace    — dev/ synthetic mount
  ├─ processNamespace    ProcessNamespace   — proc/ synthetic mount
  ├─ sysNamespace        SysNamespace       — sys/ synthetic mount
  │
  ├─ adminProcess        AdminProcess   — process/thread lifecycle + syscall dispatch
  ├─ schedulerService    SchedulerService — Scheduler + RoundRobinPolicy
  ├─ threadService       ThreadService  — ThreadManager wrapper
  ├─ syncService         SyncService    — WaitManager + SleepManager
  ├─ ipcService          IpcService     — IPCMessage queues
  └─ socketManager       SocketManager  — AF_LOCAL sockets
```

---

## Boot initialization order

**File:** `src/kernel/core/kernel.cc`

```
archBootstrap()                     // wire Arch struct to x86
arch.cpu->initialize()              // GDT, protected mode
virtualMemory->initialize()         // paging, page tables
kernelMemory->initialize()          // heap and DMA pool
processMemory->initialize()

arch.cpu->initializeTimer()         // PIT — not yet triggering IRQs

core.deviceManager.initialize()
core.videoManager.initialize()   core.deviceManager.subscribe(&videoManager)
core.inputManager.initialize()   core.deviceManager.subscribe(&inputManager)
                                 core.deviceManager.subscribe(&core.clock)
core.blockManager.initialize()   core.deviceManager.subscribe(&blockManager)
core.busManager.initialize()     core.deviceManager.subscribe(&busManager)

arch.cpu->initializeSMP()
core.storageManager.initialize()
installDrivers(&core.deviceManager)         // register all driver subscribers
installPlatformDevices(&core.deviceManager) // publish CPU, PCI bus, IDE, VGA, RTC
core.busManager.scanBuses()                 // PCI → IDE → drivers fire

core.kernelServices.init(&core.clock)
core.fileSystem.initialize()
core.deviceNamespace.initialize(&core.fileSystem)
core.processNamespace.initialize(&core.fileSystem)
core.sysNamespace.initialize(&core.fileSystem)

core.adminProcess.initialize()     // creates ThreadManager, ProcessManager,
                                   // WaitManager, SleepManager, Scheduler, IpcService
arch.eventHandler = &core.adminProcess
arch.interrupt->initialize()       // IDT loaded — interrupts active from here
arch.cpu->initializeCPUs()
arch.cpu->startKernel()            // load TSS, APs begin scheduling

// enableConcurrency() on all allocators + deviceManager
// → creates boot_finalize kernel task → BSP enters scheduler loop
```

---

## Service details

### DeviceManager

**File:** `src/kernel/core/device/DeviceManager.h`

Central registry for all hardware. Any code can subscribe to receive new devices, or look up a device by class and name:

```cpp
void subscribe(IDeviceSubscriber* s);               // receive future addDevice calls
void addDevice(IDevice* device);                    // notify all subscribers
IDevice* getDevice(const char* category, const char* name);
IProcessHandleObject* createHandle(IDevice* device);
```

---

### VideoManager / InputManager / BlockManager

These are specialized subscribers that maintain a "current primary" device. Code that needs video or input queries them instead of scanning `DeviceManager` directly.

| Manager | What it tracks | Key method |
|---|---|---|
| `VideoManager` | Primary framebuffer device | `getPrimary() → IVideoDevice*` |
| `InputManager` | Keyboard and mouse event sources | `setEventListener(IInputEventListener*)` |
| `BlockManager` | Block devices feeding the cache layer | `getBlockCache(IBlockDevice*) → IBlockDevice*` |

---

### StorageManager

Sits between raw block devices and the VFS. When a block device is published, `StorageManager` probes for an MBR, creates `PartitionDevice` objects for each partition, and mounts FAT32 volumes into the VFS:

```
IdeDiskDevice published
  → BlockManager wraps it in block cache
    → StorageManager::onDevice()
        → reads MBR → creates PartitionDevice per partition
            → FAT32::probe() → mounts as VolumeMount
                → VirtualFileSystem::addMount("a/")
```

---

### KernelServices

**File:** `src/kernel/core/KernelServices.h`

Thin wrapper that exposes `ITimeProvider` to userspace syscalls:

```cpp
class KernelServices : public IKernelServices {
public:
    void init(ITimeProvider* tp) { _time = tp; }
    ITimeProvider* clock() override { return _time; }
};
```

---

### AdminProcess

**File:** `src/kernel/core/process/AdminProcess.h`

The largest service. It owns the process and thread subsystem and implements `IArchEventHandler` so exception/syscall assembly stubs can call it directly:

```cpp
class AdminProcess : public IArchEventHandler {
public:
    void initialize();

    // Process lifecycle
    int      createProcess(IProcessImageBuilder* builder, int priority);
    Process* getProcess(int pid);
    void     killCurrentProcess();

    // Kernel tasks (ring 0 threads)
    int      createKernelTask(void (*fn)(void*), void* arg, int priority);

    // Timer tick (called by IRQ handler)
    void     tick();
    void     sleep(Thread* t, u32 ticks);
    u64      totalTicks();

    // IArchEventHandler
    bool onPageFault(void* addr, u32 errorCode, u32 eip) override;
    void onException(ExceptionType type, u32 errorCode)  override;
    u32  onSyscall(u32 cmd, u32 p1, u32 p2,
                   u32 p3, u32 p4, u32 p5)               override;
};
```

---

### ThreadManager and ProcessManager

**Files:** `src/kernel/core/process/ThreadManager.h`, `ProcessManager.h`

Directory and lifecycle objects. They do not touch the scheduler — that coordination lives in `AdminProcess`.

```cpp
// ThreadManager
int     registerThread(Thread* t);    // assign tid, add to table
void    unregisterThread(Thread* t);
Thread* getByTid(int tid);
void    enqueueZombie(Thread* t);
void    reapZombies(int cpuId);

// ProcessManager
Process* create(IProcessImage* image, int priority);
Process* getByPid(int pid);
void     unregisterProcess(Process* p);
void     enqueueZombie(Process* p);
void     reapZombies();
```

---

### WaitManager and SleepManager

**Files:** `src/kernel/core/process/WaitManager.h`, `SleepManager.h`

Intrusive-list queues for blocked threads. Both are safe to call from IRQ context (SpinlockIrq inside).

```cpp
// WaitManager
void registerWait(Thread* t, WaitReason reason, u32 object);
bool dequeueWaiter(WaitReason reason, u32 object, Thread** out);
void cancelWait(Thread* t);

// SleepManager
void addSleeper(Thread* t, u32 wakeupTick);
bool dequeueExpired(u32 now, Thread** out);
void cancelSleep(Thread* t);
```

---

### IpcService

**File:** `src/kernel/core/ipc/IpcService.h`

Message-passing between processes. Each process has an inbox (`MessageQueueIpc`). `sendMessage()` appends to the target's inbox and wakes any waiting receiver. `receiveMessage()` blocks if the inbox is empty.

```cpp
int  sendMessage(int receiverPid, const IPCMessage& msg);
bool receiveMessage(IPCMessage& msg);
```

---

### SocketManager

**File:** `src/kernel/core/socket/SocketManager.h`

AF_LOCAL socket state machine. Sockets are identified by name strings (the equivalent of filesystem paths in UNIX domain sockets).

```cpp
Socket* create(eSocketDomain, eSocketType);
int     bind   (Socket* s, const char* name);
int     listen (Socket* s, int backlog);
int     connect(Socket* client, const char* name);
Socket* accept (Socket* listener);       // blocks
int     send   (Socket* s, const void* buf, u32 len);
int     recv   (Socket* s, void* buf, u32 len);  // blocks
void    shutdown(Socket* s, int how);
void    destroy(Socket* s);
```

---

## Two-mode concurrency

All allocators and `DeviceManager` use a two-mode lock pattern:

```
Phases 1–3 (single-threaded, interrupts off):
  _concurrent = false → no locks, direct access

After arch.interrupt->initialize():
  enableConcurrency() → _concurrent = true → SpinlockIrq on every mutation
```

This eliminates all locking overhead during the sequential boot path while ensuring full SMP safety once the scheduler is active.
