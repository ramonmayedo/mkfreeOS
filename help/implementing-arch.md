# Implementing a New Architecture

mkfreeOS isolates every hardware-specific operation behind eight pure virtual interfaces stored in the `Arch` struct. To port the kernel to a new architecture (ARM64, RISC-V, etc.) you implement all eight interfaces and wire them in `archBootstrap()`.

---

## The Arch struct

**File:** `src/kernel/architecture/arch.h`

```cpp
struct Arch {
    IArchIO            *io;
    IArchInterrupt     *interrupt;
    IArchVirtualMemory *virtualMemory;
    IArchCPU           *cpu;
    IArchEventHandler  *eventHandler;    // set by kernel.cc, not by archBootstrap
    IArchDebug         *debug;
    IArchAtomic        *atomic;
    IMemoryMapProvider *memoryMap;
};

extern Arch arch;         // global singleton, zero-initialized
void archBootstrap();     // defined by each architecture port
```

`archBootstrap()` is the only function an architecture port must define. It runs before anything else — before paging, before the heap, before any C++ runtime. Its sole job is to fill `arch.*` with concrete implementation pointers.

---

## x86 reference implementation

**Files:** `src/kernel/architecture/x86/X86Components.h/.cc`

The x86 port aggregates all implementations in a single `X86Components` struct:

```cpp
struct X86Components {
    X86CpuInfo         cpu;
    ModeProtected      modeProtected;
    IArchLog*          log;
    Io                 port;              // IArchIO
    IntHandler         intHandler;       // IArchInterrupt
    Pit8253            pit8253;
    VirtualMemoryX86   virtualMemoryX86; // IArchVirtualMemory
    Architecture       architecture;
    X86Cpu             archCpu;          // IArchCPU
    X86Debug           debug;            // IArchDebug
    Atomic             archAtomic;       // IArchAtomic
    MemoryMapProvider  memoryMap;        // IMemoryMapProvider (reads E820 from 0x2000)
};

extern X86Components x86;
```

```cpp
void archBootstrap() {
    arch.io            = &x86.port;
    arch.interrupt     = &x86.intHandler;
    arch.virtualMemory = &x86.virtualMemoryX86;
    arch.cpu           = &x86.archCpu;
    arch.debug         = &x86.debug;
    arch.atomic        = &x86.archAtomic;
    arch.memoryMap     = &x86.memoryMap;
    x86.log            = &core.log;
}
```

---

## Interface reference

### IArchIO — port-mapped I/O

**File:** `src/kernel/architecture/IArchIO.h`

```cpp
class IArchIO {
public:
    virtual void write8 (u32 addr, u8  value) = 0;
    virtual void write16(u32 addr, u16 value) = 0;
    virtual void write32(u32 addr, u32 value) = 0;
    virtual u8   read8  (u32 addr) = 0;
    virtual u16  read16 (u32 addr) = 0;
    virtual u32  read32 (u32 addr) = 0;
    virtual void readWords (u32 port, u16* buf,       u32 count) = 0;
    virtual void writeWords(u32 port, const u16* buf, u32 count) = 0;
};
```

x86 uses `in`/`out` instructions. On MMIO-only architectures (ARM64), map these to memory-mapped register reads/writes.

---

### IArchInterrupt — IRQ management

**File:** `src/kernel/architecture/IArchInterrupt.h`

```cpp
class IArchInterrupt {
public:
    virtual void initialize()                                                   = 0;
    virtual void enable()                                                       = 0;
    virtual void disable()                                                      = 0;
    virtual InterruptState saveDisable()                                        = 0;
    virtual void restore(InterruptState state)                                  = 0;
    virtual void registerHandler(IrqLine irq,
                                 void (*fn)(void* ctx, IrqLine irq),
                                 void* ctx)                                     = 0;
    virtual void endOfInterrupt(IrqLine irq)                                    = 0;
};
```

`saveDisable()` saves the current interrupt flag and disables interrupts atomically. `restore()` reinstates the saved state. x86 uses `pushfd/cli/popfd`; ARM64 would use `mrs/msr daif`.

---

### IArchVirtualMemory — MMU control

**File:** `src/kernel/architecture/IArchVirtualMemory.h`

```cpp
class IArchVirtualMemory {
public:
    virtual void  initialize()                                                  = 0;
    virtual void* createAddressSpace(void* physPageDir, void* virtualPageDir)  = 0;
    virtual void  destroyAddressSpace(void* addressSpace)                      = 0;
    virtual void* wrapAddressSpace(void* physDir, void* virtualDir)            = 0;
    virtual bool  registerPageTable(void* addressSpace, void* virtualAddress,
                                    void* physTable, void* virtualTable,
                                    u32 flags)                                  = 0;
    virtual bool  unregisterPageTable(void* addressSpace, void* virtualAddress) = 0;
    virtual bool  mapPage(void* addressSpace, void* virtualAddress,
                          void* physicalAddress, u32 flags)                     = 0;
    virtual bool  mapDevicePage(void* virtualAddress, void* physicalAddress)   = 0;
    virtual bool  unmapPage(void* addressSpace, void* virtualAddress)          = 0;
    virtual void* translateAddress(void* addressSpace, void* virtualAddress)   = 0;
    virtual void  switchAddressSpace(void* addressSpace)                       = 0;
    virtual void  activateAddressSpace(void* handle)                           = 0;
    virtual void  activateKernelAddressSpace()                                 = 0;
    virtual void* readActiveAddressSpace()                                     = 0;
    virtual void  invalidatePage(void* virtualAddress)                         = 0;
    virtual void  cloneKernelMappings(void* addressSpace)                      = 0;
    virtual void  walkAddressSpace(void* addressSpace,
                                   IPageTableVisitor* visitor)                 = 0;
};
```

---

### IArchCPU — processor control

**File:** `src/kernel/architecture/IArchCPU.h`

```cpp
class IArchCPU {
public:
    // Low-level
    virtual void idle()                                                         = 0;
    virtual void setKernelStack(u64 stack)                                      = 0;
    virtual void switchContext(u64* oldStack, u64 newStack)                     = 0;

    // Thread context factories
    virtual IArchThreadContext* createUserContext(u64 entryPoint, u64 userStack) = 0;
    virtual IArchThreadContext* createKernelContext(u64 entryPoint, u64 arg)    = 0;

    // Power
    virtual void reset()                                                        = 0;
    virtual void shutDown()                                                     = 0;

    // Boot sequence
    virtual void initialize()                                                   = 0;
    virtual void initializeTimer()                                              = 0;
    virtual void initializeSMP()                                                = 0;
    virtual void initializeCPUs()                                               = 0;
    virtual void startKernel()                                                  = 0;

    // Identity
    virtual const char* getVendor()                                             = 0;
    virtual ICpuDevice* getDevice()                                             = 0;

    // SMP
    virtual u32  currentCpuId()                                                 = 0;
    virtual u32  cpuCount()                                                     = 0;
    virtual void sendReschedIpi(u32 targetCpuId)                                = 0;

    // Debug
    virtual u32 backtrace(BacktraceFrame* out, u32 maxDepth)                    = 0;
};
```

`switchContext()` is the core of preemption: it saves callee-saved registers on the outgoing stack, writes the outgoing SP to `*oldStack`, loads `newStack` as the new SP, and restores callee-saved registers of the incoming thread.

---

### IArchEventHandler — exception and syscall dispatch

**File:** `src/kernel/architecture/IArchEventHandler.h`

```cpp
class IArchEventHandler {
public:
    virtual bool onPageFault(void* addr, u32 errorCode, u32 eip)   = 0;
    virtual void onException(ExceptionType type, u32 errorCode)    = 0;
    virtual void saveCurrentContext(void* frame)                   = 0;
    virtual u32  onSyscall(u32 cmd, u32 p1, u32 p2,
                           u32 p3, u32 p4, u32 p5)                 = 0;
};
```

This is the only interface not set by `archBootstrap()`. The kernel sets `arch.eventHandler = &core.adminProcess` after `AdminProcess::initialize()`. The assembly stub for each exception/syscall calls the matching virtual method.

---

### IArchDebug — register capture

**File:** `src/kernel/architecture/IArchDebug.h`

```cpp
struct RegisterDump {
    u64 ip, sp, flags;
    u64 registers[16];
};

class IArchDebug {
public:
    virtual void captureRegisters(RegisterDump& dump) = 0;
};
```

---

### IArchAtomic — atomic operations

**File:** `src/kernel/architecture/IArchAtomic.h`

```cpp
class IArchAtomic {
public:
    // Legacy spinlock helpers
    virtual u32  testAndSet(volatile u32* addr, u32 val)                       = 0;
    virtual void release(volatile u32* addr)                                   = 0;
    virtual void relax()                                                       = 0;

    // CAS / fetch-add / fetch-sub
    virtual bool compareExchange(volatile u32* addr, u32 expected, u32 desired) = 0;
    virtual u32  fetchAdd(volatile u32* addr, u32 delta)                       = 0;
    virtual u32  fetchSub(volatile u32* addr, u32 delta)                       = 0;

    // Memory barriers
    virtual void barrierAcquire()                                              = 0;
    virtual void barrierRelease()                                              = 0;
    virtual void barrierFull()                                                 = 0;

    // Ordered load/store/exchange/CAS
    virtual u32  load    (const volatile u32* addr, MemoryOrder order)         = 0;
    virtual void store   (volatile u32* addr, u32 val, MemoryOrder order)      = 0;
    virtual u32  exchange(volatile u32* addr, u32 val, MemoryOrder order)      = 0;
    virtual bool cmpxchg (volatile u32* addr, u32* expected, u32 desired,
                          MemoryOrder success, MemoryOrder failure)            = 0;
    virtual u32  fetchAddOrdered(volatile u32* addr, u32 delta,
                                 MemoryOrder order)                            = 0;
    virtual u32  fetchSubOrdered(volatile u32* addr, u32 delta,
                                 MemoryOrder order)                            = 0;
};
```

x86 uses `lock xchg`, `lock cmpxchg`, `lock xadd`, `mfence/lfence/sfence`. ARM64 uses `ldaxr/stlxr` and `dmb ish`.

---

### IMemoryMapProvider — physical memory map

**File:** `src/kernel/architecture/IMemoryMapProvider.h`

```cpp
enum class MemoryRegionType {
    Usable, Reserved, AcpiReclaimable, AcpiNvs, Mmio, BadMemory, Unknown
};

struct PhysicalMemoryRegion {
    u64 base;
    u64 length;
    MemoryRegionType type;
};

class IMemoryMapProvider {
public:
    virtual bool getMemoryMap(PhysicalMemoryRegion* out,
                              u32 maxEntries, u32* countOut) = 0;
};
```

The x86 implementation reads the E820 table captured by the secondary bootloader at physical address `0x2000`. On other architectures this could come from a Device Tree blob or UEFI memory map.

---

## Porting checklist

| Step | What to do |
|---|---|
| 1 | Create `src/kernel/architecture/<arch>/` directory |
| 2 | Implement all 8 interfaces (a single `<Arch>Components` struct works well) |
| 3 | Write `archBootstrap()` to fill `arch.*` with your implementations |
| 4 | Write an assembly entry point that calls `archBootstrap()` then `start()` |
| 5 | Write assembly stubs for exceptions and syscalls that call `arch.eventHandler->on*()` |
| 6 | Write `switchContext()` in assembly — saves/restores callee-saved registers per your ABI |
| 7 | Implement `IArchThreadContext` — the per-thread register snapshot for context switching |
| 8 | Add a CMake toolchain file at `src/cmake/toolchain-<arch>.cmake` |
| 9 | Add a CMake preset in `src/CMakePresets.json` |

The kernel core (`src/kernel/core/`) does not need to change. All hardware dependencies go through `arch.*`.
