# Architecture Adapters

The kernel core is fully architecture-agnostic. All hardware-specific behavior is hidden behind a set of interfaces defined in `src/kernel/architecture/`. A single `Arch` struct aggregates pointers to concrete implementations that are wired up once at boot by `archBootstrap()`.

## The `Arch` struct

**File:** `src/kernel/architecture/arch.h`

```cpp
struct Arch {
    IArchIO            *io;           // port I/O (in/out instructions)
    IArchInterrupt     *interrupt;    // IDT, IRQ enable/disable, EOI
    IArchVirtualMemory *virtualMemory;// page tables, CR3, TLB
    IArchCPU           *cpu;          // context switch, SMP, TSS
    IArchEventHandler  *eventHandler; // page faults, exceptions, syscalls
    IArchDebug         *debug;        // register capture on panic
    IArchAtomic        *atomic;       // CAS, fetch-add, memory barriers
    IMemoryMapProvider *memoryMap;    // E820 physical memory map
};

extern Arch arch;
```

`archBootstrap()` is a function resolved by the linker to the active architecture. It populates every field and injects the kernel logger into the arch layer.

---

## Interfaces

### IArchIO — Port I/O

**File:** `src/kernel/architecture/IArchIO.h`

Abstracts 8/16/32-bit x86 `in`/`out` port operations.

```cpp
virtual void write8 (u32 port, u8  val);
virtual void write16(u32 port, u16 val);
virtual void write32(u32 port, u32 val);
virtual u8   read8  (u32 port);
virtual u16  read16 (u32 port);
virtual u32  read32 (u32 port);
virtual void readWords (u32 port, u16* buf, u32 count);
virtual void writeWords(u32 port, const u16* buf, u32 count);
```

**x86 implementation:** `architecture/x86/Io.h` — `class Io : public IArchIO`  
Used by: PIC8259, PIT8253, PCI config space, IDE controller.

---

### IArchInterrupt — Interrupt control

**File:** `src/kernel/architecture/IArchInterrupt.h`

```cpp
virtual void initialize();
virtual void enable();                          // sti
virtual void disable();                         // cli
virtual InterruptState saveDisable();           // save EFLAGS.IF, then cli
virtual void restore(InterruptState state);     // restore saved IF
virtual void registerHandler(IrqLine irq,
    void (*fn)(void*, IrqLine), void* ctx);
virtual void endOfInterrupt(IrqLine irq);       // EOI to PIC/IOAPIC
```

`saveDisable()` / `restore()` safely nest IRQ state — used inside spinlocks.

**x86 implementation:** `architecture/x86/IntHandler.h` — `class IntHandler : public IArchInterrupt`  
Manages PIC8259, IOAPIC, and LAPIC internally.

**Kernel usage:** Drivers call `core.interruptManager.registerHandler()` — a facade over `arch.interrupt` — so they never touch the arch layer directly.

---

### IArchVirtualMemory — Page tables and MMU

**File:** `src/kernel/architecture/IArchVirtualMemory.h`

```cpp
virtual void  initialize();
virtual void* createAddressSpace(void* physDir, void* virtDir);
virtual void  destroyAddressSpace(void* space);
virtual bool  mapPage(void* space, void* virt, void* phys, u32 flags);
virtual bool  mapDevicePage(void* virt, void* phys);       // cache-disabled
virtual bool  unmapPage(void* space, void* virt);
virtual void* translateAddress(void* space, void* virt);
virtual void  switchAddressSpace(void* space);              // load CR3
virtual void  activateAddressSpace(void* handle);
virtual void  activateKernelAddressSpace();
virtual void  invalidatePage(void* virt);                   // INVLPG
virtual void  cloneKernelMappings(void* space);
virtual void  walkAddressSpace(void* space, IPageTableVisitor*);
```

**x86 implementation:** `architecture/x86/VirtualMemoryX86.h`  
Uses two-level 32-bit paging: 10-bit PDE + 10-bit PTE + 12-bit offset.

Address space handles are opaque `AddressSpaceX86` structs holding physical (CR3-loadable) and virtual (kernel-writable) pointers to the page directory. The kernel never inspects them directly.

**x86 PTE/PDE flags:**

| Flag | Value | Meaning |
|---|---|---|
| `WM_PG_PRESENT` | `0x001` | Page mapped |
| `WM_PG_WRITE` | `0x002` | Writable |
| `WM_PG_USER` | `0x004` | User-accessible |
| `WM_PG_4MB` | `0x080` | 4 MB page (PSE) |
| `WM_PG_CACHE_DISABLED` | `0x010` | No-cache (MMIO) |

---

### IArchCPU — CPU control and threading

**File:** `src/kernel/architecture/IArchCPU.h`

```cpp
// CPU state
virtual void idle();                                        // HLT until IRQ
virtual void setKernelStack(u64 stack);                    // TSS.esp0

// Context switching
virtual void switchContext(u64* oldStack, u64 newStack);

// Thread factories
virtual IArchThreadContext* createUserContext(u64 entry, u64 userStack);
virtual IArchThreadContext* createKernelContext(u64 entry, u64 arg);

// System control
virtual void reset();
virtual void shutDown();

// Multi-phase init
virtual void initialize();          // GDT, protected mode
virtual void initializeTimer();     // PIT8253
virtual void initializeSMP();       // start Application Processors
virtual void initializeCPUs();
virtual void startKernel();         // load TSS (ltr)

// SMP
virtual u32  currentCpuId();        // 0..cpuCount()-1
virtual u32  cpuCount();
virtual void sendReschedIpi(u32 cpuId); // IPI to trigger reschedule

// Debug
virtual u32  backtrace(BacktraceFrame* out, u32 maxDepth);
```

**x86 implementation:** `architecture/x86/X86Cpu.h` — `class X86Cpu : public IArchCPU`  
**x64 implementation:** `architecture/x64/X64Cpu.h` — same interface, long-mode registers.

---

### IArchThreadContext — Per-thread register state

**File:** `src/kernel/architecture/IArchThreadContext.h`

One instance per thread. Created by `IArchCPU::createUserContext()` / `createKernelContext()`.

```cpp
virtual u64  initializeKernelStack(u8* stackBase, u64 stackTop);
virtual void saveInterruptFrame(void* frameBase);
```

**x86:** Builds an IRET frame on the kernel stack for first activation.

---

### IArchDebug — Register capture

**File:** `src/kernel/architecture/IArchDebug.h`

```cpp
struct RegisterDump {
    u64 ip, sp, flags;
    u64 registers[16];
};

virtual void captureRegisters(RegisterDump& dump);
```

**x86:** Reads EAX, EBX, ECX, EDX, ESI, EDI, EBP, CR0, CR2, CR3 via inline asm.  
Called from `Log::kernelStop()` on panic.

---

### IArchAtomic — Atomic ops and memory barriers

**File:** `src/kernel/architecture/IArchAtomic.h`

```cpp
enum MemoryOrder { moRelaxed, moAcquire, moRelease, moAcqRel, moSeqCst };

// Legacy wrappers
virtual u32  testAndSet(volatile u32* addr, u32 val);   // acquire
virtual void release(volatile u32* addr);               // release store
virtual void relax();                                   // PAUSE hint

// Standard ops (seqCst)
virtual bool compareExchange(volatile u32* addr, u32 expected, u32 desired);
virtual u32  fetchAdd(volatile u32* addr, u32 delta);
virtual u32  fetchSub(volatile u32* addr, u32 delta);

// Barriers
virtual void barrierAcquire();
virtual void barrierRelease();
virtual void barrierFull();

// Explicit ordering
virtual u32  load    (const volatile u32* addr, MemoryOrder order);
virtual void store   (volatile u32* addr, u32 val, MemoryOrder order);
virtual u32  exchange(volatile u32* addr, u32 val, MemoryOrder order);
virtual bool cmpxchg (volatile u32* addr, u32* expected, u32 desired,
                      MemoryOrder success, MemoryOrder failure);
```

**x86 implementation:** Uses GCC `__atomic_*` builtins (LOCK CMPXCHG, LOCK XADD, MFENCE).  
Exploits x86-TSO: `moRelaxed` maps efficiently without extra fences.

---

### IArchEventHandler — Exceptions and syscalls

**File:** `src/kernel/architecture/IArchEventHandler.h`

```cpp
enum ExceptionType {
    EX_DIVIDE_ERROR, EX_DEBUG, EX_NMI, EX_BREAKPOINT,
    EX_INVALID_OPCODE, EX_GENERAL_PROTECTION, EX_STACK_FAULT, EX_PAGE_FAULT
};

virtual bool onPageFault(void* addr, u32 errorCode, u32 eip);
virtual void onException(ExceptionType type, u32 errorCode);
virtual void saveCurrentContext(void* frame);
virtual u32  onSyscall(u32 cmd, u32 p1, u32 p2, u32 p3, u32 p4, u32 p5);
```

**Implementation:** `AdminProcess` in `core/process/`.  
Assigned to `arch.eventHandler` during boot: `arch.eventHandler = &core.adminProcess`.

---

### IMemoryMapProvider — Physical memory discovery

**File:** `src/kernel/architecture/IMemoryMapProvider.h`

```cpp
struct PhysicalMemoryRegion {
    u64 base, length;
    MemoryRegionType type; // Usable, Reserved, AcpiReclaimable, Mmio, …
};

virtual bool getMemoryMap(PhysicalMemoryRegion* out, u32 max, u32* countOut);
```

**x86:** Reads the E820 table captured by `soloader.asm` at address `0x2000`.

---

### IPageTableVisitor — Page table traversal

**File:** `src/kernel/architecture/IPageTableVisitor.h`

Observer pattern for iterating page tables without exposing their structure.

```cpp
virtual void onPage(void* virtualAddress, void* physicalAddress);
virtual void onPageTable(void* ptPhys, void* ptVirt);
```

Used by `IArchVirtualMemory::walkAddressSpace()` for process fork and cleanup.

---

## x86 bootstrap

**File:** `src/kernel/architecture/x86/X86Components.h`

All x86 implementations live in a single global struct:

```cpp
struct X86Components {
    X86CpuInfo         cpu;
    ModeProtected      modeProtected;   // IDT, GDT
    IArchLog*          log;             // injected kernel logger
    Io                 port;            // IArchIO
    IntHandler         intHandler;      // IArchInterrupt
    Pit8253            pit8253;         // timer
    VirtualMemoryX86   virtualMemoryX86;// IArchVirtualMemory
    Architecture       architecture;    // reset/shutdown
    X86Cpu             archCpu;         // IArchCPU
    X86Debug           debug;           // IArchDebug
    Atomic             archAtomic;      // IArchAtomic
    MemoryMapProvider  memoryMap;       // IMemoryMapProvider (E820)
};

extern X86Components x86;
```

`archBootstrap()` wires everything to `arch`:

```cpp
void archBootstrap() {
    arch.io            = &x86.port;
    arch.interrupt     = &x86.intHandler;
    arch.virtualMemory = &x86.virtualMemoryX86;
    arch.cpu           = &x86.archCpu;
    arch.debug         = &x86.debug;
    arch.atomic        = &x86.archAtomic;
    arch.memoryMap     = &x86.memoryMap;
    x86.log            = &core.log;     // inject logger into arch layer
}
```

---

## Design principles

- **Singleton per arch** — all implementations stored in `X86Components`; no heap allocation for arch objects.
- **Opaque handles** — `addressSpace`, `InterruptState`, page directory pointers are arch-opaque; core never inspects them.
- **Dependency injection** — `IArchLog* log` is injected into x86 during bootstrap to avoid circular dependencies between arch/ and core/.
- **Facade pattern** — `InterruptManager` and `VirtualMemory` in core wrap the arch interfaces so drivers don't call `arch.*` directly.
- **Linker resolution** — `archBootstrap()` is resolved by the build system to the target architecture; no runtime dispatch needed.
