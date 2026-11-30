# Memory Subsystem

The memory subsystem is organized in three layers. Each layer abstracts the complexity from the one above it.

```
Layer 3 ── ProcessAddressSpace / KernelMemoryManager / SharedMemoryManager
Layer 2 ── VirtualMemory  (pool registry, arch delegation)
Layer 1 ── BitmapPageAllocator / PhysicalMemoryAllocator  (physical frames)
              └── IArchVirtualMemory  (page tables, CR3)
```

---

## Layer 1 — Physical page tracking

### BitmapPageAllocator

**File:** `src/kernel/core/memory/BitmapPageAllocator.h`

Tracks physical page availability with a packed bitmap (8 pages per byte).

**Algorithm:** Next-fit with two-pass scan and byte-level skip optimization.
- Maintains a `hintBit` cursor (last allocation point).
- First pass: scan from `hintBit` to end. Second pass: wrap from 0 to `hintBit`.
- Skips fully-occupied bytes (`bitmap[b] == 0xFF`) in one operation — reduces O(pageCount) to O(count) in common cases.

**Two-mode design:** Boot is single-threaded so no locking is needed early. After `enableConcurrency()` is called, `SpinlockIrq` protects all allocations. Function pointers are swapped at that point.

```cpp
void initialize(u32 totalPages, u32 reservedPages, u8* bitmap);
u32  allocatePages(u32 count);    // returns page index or INVALID_PAGE_INDEX
void freePages(u32 index, u32 count);
void enableConcurrency();         // activates SpinlockIrq
u32  totalPages();
u32  usedPages();
```

**Global instances:**
- `g_physBitmapAlloc` — physical RAM
- `g_kernelPagePoolAlloc` — kernel page structures
- `g_kernelHeapAlloc` — kernel heap

### PhysicalMemoryAllocator

**File:** `src/kernel/core/memory/PhysicalMemoryAllocator.h`

Wraps `BitmapPageAllocator` to implement the `IPhysicalMemory` interface.

```cpp
void* allocatePage();
void* allocateContiguous(u32 count);   // for DMA
void  freePage(void* phys);
void  freeContiguous(void* phys, u32 count);
```

---

## Layer 2 — Virtual memory

### MemoryPool

**File:** `src/kernel/core/memory/MemoryPool.h`

Bridges a virtual address zone with a physical allocator and the architecture MMU layer. The basic allocation unit of the kernel.

```
allocatePage()
  1. Get virtual address from MemoryZone
  2. Allocate physical frame from IPhysicalMemory
  3. Map virt → phys via IArchVirtualMemory
```

```cpp
u8*  allocatePage();
u8*  allocatePages(u32 count);
u8*  allocateZeroPage(u32* physOut);   // allocate + zero + return physical addr
void freePage(u8* virt);
void freePages(u8* virt, u32 count);
```

### KernelPagePool

**File:** `src/kernel/core/memory/KernelPagePool.h`

Thin wrapper over `MemoryPool` for kernel page directory and page table frames. Tracks `usedPages()` / `totalPages()` for observability.

**Virtual range:** `VM_KERNEL_PAGE_HEAP` → `VM_KERNEL_PAGE_HEP_END` (128 MB)

### UserMemoryPool

**File:** `src/kernel/core/memory/UserMemoryPool.h`

Per-process allocator for user-space virtual pages.

```cpp
void  allocatePage(void* vaddr);              // allocate phys + map to vaddr
void  mapPage(void* vaddr, void* paddr);      // map existing physical page (SHM)
void  unmapPage(void* vaddr);                 // unmap without freeing (SHM detach)
void  freePage(void* vaddr);                  // unmap + free physical
void  freeAll();                              // process exit — walk + free all pages
```

If the target page table is missing during `mapPage`, it is allocated from the kernel page pool on the spot.

### MmioPool

**File:** `src/kernel/core/memory/MmioPool.h`

Reserves kernel virtual address space for device memory-mapped I/O regions. No physical frame allocation — device memory is external to RAM.

```cpp
void* mapDevice(void* physAddr, u32 pages);   // reserve VA + map phys → virt
void  unmapDevice(void* virtAddr, u32 pages);
```

**Virtual range:** `VM_KERNEL_MMIO_START` → `VM_KERNEL_MMIO_END` (240 MB)

### VirtualMemory

**File:** `src/kernel/core/memory/VirtualMemory.h`

Central coordinator. Owns the global kernel pools, provides a named pool registry, and delegates MMU operations to `IArchVirtualMemory`.

```cpp
u8*   allocatePage();
void  map(void* space, void* virt, void* phys, u32 flags);  // space=nullptr → kernel
void* createAddressSpace();
void  activateAddressSpace(void* handle);           // loads CR3
void  activateKernelAddressSpace();
void  registerPool(MemoryPool*);
MemoryPool* getPool(const char* name);
void  enableConcurrency();                          // activates locking in all allocators
```

**Global pools (file-scope static):**
- `g_kernelPagePool` — page directory / page table structures
- `g_kernelHeapPool` — kernel heap (1 GB range)

---

## Layer 3 — Process and device memory

### ProcessAddressSpace

**File:** `src/kernel/core/memory/ProcessAddressSpace.h`

One instance per process. Owns the page directory and the per-process `UserMemoryPool`.

**Initialize sequence:**
1. Save current active address space.
2. Allocate new page directory — clone kernel mappings.
3. Activate new address space (load CR3).
4. Allocate virtual copy of PD for kernel to manipulate.
5. Create `UserMemoryPool`.

**Heap management:**
```
brkStart ── heap base (fixed at process creation)
brkCurrent ── current break pointer
brkLimit ── maximum allowed break
sbrk(increment) ── extends or shrinks heap
```

```cpp
void  initialize();
void  mapPage(void* vaddr, void* paddr = nullptr);
void  unmapPage(void* vaddr);
void  mapFaultPage(void* vaddr);         // called on page fault
void  destroy();                          // freeAll + free page directory
void  restorePrevious();                  // re-activate saved CR3
u32   sbrk(s32 increment);
```

### KernelMemoryManager

**File:** `src/kernel/core/memory/KernelMemoryManager.h`

Kernel side of device memory and DMA buffers.

```cpp
DeviceMemory* createDeviceMemory(u32 phys, u32 size, const char* name);
void*         mapDeviceMemory(u32 phys, u32 size, const char* name);
u8*           allocateDma(const char* name, u32 pages, u32* physOut);
void          freeDma(u8* virt);
KernelPagePool* createPool(u32 pages);
```

**Pools:**
- MMIO: `g_mmioPool` — `VM_KERNEL_MMIO_START` → `VM_KERNEL_MMIO_END`
- DMA: `g_dmaPool` — `VM_KERNEL_DMA` → `VM_KERNEL_DMA_END` (16 MB)

---

## Kernel heap allocator (Malloc)

**File:** `src/kernel/core/memory/Malloc.h`

First-fit allocator with adjacent-block coalescing.

**Block header (5 bytes, packed):**
```cpp
struct MallocHeader {
    u8  pgsize : 2;  // page size category
    u8  used   : 1;  // in-use flag
    u8  option : 5;
    u32 size;        // total block size including header
} __attribute__((packed));
```

**Allocation:** Walk from `heapStart`, find first free block ≥ requested size, split if oversized, mark used.  
**Deallocation:** Mark unused, then walk to coalesce adjacent free blocks.  
**Heap expansion:** `bsrk(pages)` allocates more pages from the kernel heap pool.

Same two-mode design as `BitmapPageAllocator` — no locks at boot, `SpinlockIrq` after `enableConcurrency()`.

**Virtual range:** `VM_KERNEL_HEAP` → `VM_KERNEL_HEAP_END` (~960 MB)

---

## Virtual address layout (32-bit)

```
0x00000000 ┬─ User Code / Data / BSS
0x00400000 ├─ Kernel Page Directory + Page 1          (4 MB)
0x00800000 ├─ Kernel Page Pool (PDEs, PTEs, buffers) (128 MB)
0x08000000 ├─ Kernel Heap (malloc/free)              (960 MB)
0x40000000 ├─ User Process Pages (virtual)            (1 GB)
0x80000000 ├─ User Stack (grows down)                 (512 MB)
0xA0000000 ├─ Shared Memory Regions (System V IPC)   (512 MB)
0xC0000000 ├─ DMA Buffers (phys-contiguous)           (16 MB)
0xF0000000 ├─ MMIO (device BARs, PCI config)         (240 MB)
0xFF000000 └─ (end of 4 GB space)
```

---

## Key allocation paths

### Page fault → allocate user page
```
Page fault
  → IArchEventHandler::onPageFault()
    → ProcessAddressSpace::mapFaultPage(vaddr)
      → UserMemoryPool::allocatePage(vaddr)
        → IPhysicalMemory::allocatePage()         // get physical frame
          → BitmapPageAllocator::allocatePages(1)
        → IArchVirtualMemory::mapPage()           // write PTE
          → (allocate PT from kernel page pool if missing)
          → INVLPG
        → memset(vaddr, 0, 4096)
```

### Kernel malloc
```
malloc(size)
  → Malloc::_mallocFn(size)                      // early or concurrent dispatch
    → walk heap from heapStart
      → find first free block >= size
        → split if oversized
        → mark used
      → (if heap exhausted: bsrk() → MemoryPool::allocatePage())
```

### DMA buffer allocation
```
KernelMemoryManager::allocateDma(name, pages, physOut)
  → IPhysicalMemory::allocateContiguous(pages)   // contiguous physical frames
  → For each page i:
      IArchVirtualMemory::mapPage(virt[i], phys[i])
  → Track in dmaRegions[] for future freeDma()
```

---

## Shared memory

**Files:** `src/kernel/core/memory/SharedMemoryManager.h`, `SharedMemoryRegion.h`

System V IPC semantics (`shmget` / `shmat` / `shmdt`).

- `SharedMemoryManager::create(key, size)` — allocates physical pages in the shared pool, returns a region with a unique ID.
- `SharedMemoryRegion::retain()` / `release()` — reference counting. When refcount drops to zero, pages are freed.
- `ProcessAddressSpace` tracks attached regions in `LockedList<SharedMemoryMapping*>` — safely detachable per-process.
