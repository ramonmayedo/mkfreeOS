#include "VirtualMemory.h"
#include "BitmapPageAllocator.h"
#include "PhysicalMemoryAllocator.h"
//static MemoryBitmap g_physicalBitmap; // legacy — reemplazado por BitmapPageAllocator + PhysicalMemoryAllocator
#include "../KernelState.h"
//#include "../../architecture/x86/x86.h"
#include "../../architecture/arch.h"
#include "../../core/score.h"
#include "../../architecture/IPageTableVisitor.h"

extern Maps maps;
//extern X86Components  x86;
extern KernelCore core;
extern Arch  arch;

static BitmapPageAllocator     g_physBitmapAlloc;
static PhysicalMemoryAllocator g_physicalMemory(&g_physBitmapAlloc);
static VirtualMemory g_virtualMemory(nullptr, &g_physicalMemory);

VirtualMemory *virtualMemory = &g_virtualMemory;

// Storage estático de los pools base — no dependen de `new`.
// `arch` se resuelve dentro de `initialize()`; los pools se construyen con arch=nullptr
// y luego se les setea con setArch().
static BitmapPageAllocator g_kernelPagePoolAlloc;
static BitmapPageAllocator g_kernelHeapAlloc;
static MemoryZone g_kernelPagePoolZone(VM_KERNEL_PAGE_HEAP, VM_KERNEL_PAGE_HEP_END, &g_kernelPagePoolAlloc);
static MemoryZone g_kernelHeapZone    (VM_KERNEL_HEAP,      VM_KERNEL_HEAP_END,     &g_kernelHeapAlloc);
static MemoryPool g_kernelPagePool("kernel-page-pool", &g_kernelPagePoolZone, &g_physicalMemory, nullptr);
static MemoryPool g_kernelHeapPool ("kernel-heap",     &g_kernelHeapZone,     &g_physicalMemory, nullptr);

VirtualMemory::VirtualMemory(IArchVirtualMemory *aarch, IPhysicalMemory *aphysical)
    : arch(aarch), phisicalMemory(aphysical),
      kernelPagePool(nullptr), kernelHeapPool(nullptr) {}

void VirtualMemory::initialize() {
    core.log.printf("[VM] step 0 arch=%h /n", (u32) ::arch.virtualMemory);
    arch = ::arch.virtualMemory;
    core.log.printf("[VM] step 1 maps /n");
    maps.memoryPagination.ramMaxSize = VM_RAM_MAX_SIZE;
    maps.memoryPagination.ramPhisic  = 0x04000000;
    core.log.printf("[VM] step 2 setBitmap /n");
    phisicalMemory->initialize(maps.memoryPagination.ramPhisic / VM_PAGE_SIZE,
                               VM_KERNEL_END / VM_PAGE_SIZE,
                               maps.memoryPagination.bitMapPages);
    core.log.printf("[VM] step 3 arch->initialize /n");
    arch->initialize();
    core.log.printf("[VM] step 4 register pools /n");
    g_kernelPagePoolAlloc.initialize(VM_VIRTUAL_KERNEL_PAGE_POOL, 0,
                                     maps.memoryPagination.bitMapKernelPagePool);
    g_kernelPagePool.setArch(arch);
    registerPool(&g_kernelPagePool);
    kernelPagePool = &g_kernelPagePool;

    g_kernelHeapAlloc.initialize(VM_VIRTUAL_KERNEL_HEAP, 0,
                                 maps.memoryPagination.bitMapKernelHeap);
    g_kernelHeapPool.setArch(arch);
    registerPool(&g_kernelHeapPool);
    kernelHeapPool = &g_kernelHeapPool;

    core.log.printf("[VM] step 5 malloc init /n");
    core.malloc.initialize(&g_kernelHeapPool);

    core.log.printf("[VM] step 6 DONE /n");
}

void VirtualMemory::enableConcurrency() {
    //Los 3 BitmapPageAllocator file-scope pasan a modo concurrent.
    g_physBitmapAlloc.enableConcurrency();
    g_kernelPagePoolAlloc.enableConcurrency();
    g_kernelHeapAlloc.enableConcurrency();
}

void VirtualMemory::registerPool(MemoryPool* pool) {
    pools.add(pool);
}

MemoryPool* VirtualMemory::getPool(const char* name) {
    for (int i = 0; i < pools.size(); i++) {
        MemoryPool* p = pools.get(i);
        const char* n = p->getName();
        int j = 0;
        while (name[j] && n[j] && name[j] == n[j]) j++;
        if (name[j] == 0 && n[j] == 0) return p;
    }
    return nullptr;
}

// ============================================================
// Physical page allocator
// ============================================================

u8 *VirtualMemory::allocatePage() {
    return (u8*) phisicalMemory->allocatePage();
}

void VirtualMemory::releasePage(u8 *aphisicalAddress) {
    phisicalMemory->freePage(aphisicalAddress);
}

// ============================================================
// Mapping unificado (thin wrapper sobre arch)
// ============================================================

bool VirtualMemory::map(void *space, void *virtualAddress, void *phisicalAddress, u32 flags) {
    if (!arch->mapPage(space, virtualAddress, phisicalAddress, flags)) {
        if (space == nullptr)
            core.log.kernelStop("KERNEL Virtual Memory Error ,Kernel Page Frame Not Present/n");
            //x86.architecture.kernelStopScreen("KERNEL Virtual Memory Error ,Kernel Page Frame Not Present/n");
        return false;
    }
    return true;
}

// ============================================================
// Address space lifecycle
// ============================================================

u32 *VirtualMemory::createAddressSpace(u32 *phisicalAddress) {
    u8 *virt = kernelPagePool->allocateZeroPage((u32*) phisicalAddress);
    void *space = arch->createAddressSpace((void*) *phisicalAddress, virt);
    arch->destroyAddressSpace(space);
    return (u32*) virt;
}

// ============================================================
// Layer 2.5 — operaciones de espacio de usuario (sin Process*)
// ============================================================

void VirtualMemory::activateAddressSpace(void* handle) {
    arch->activateAddressSpace(handle);
}

void VirtualMemory::activateKernelAddressSpace() {
    arch->activateKernelAddressSpace();
}

