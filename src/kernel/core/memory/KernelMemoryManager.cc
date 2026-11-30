#include "KernelMemoryManager.h"
#include "VirtualMemory.h"
#include "BitmapPageAllocator.h"
#include "MemoryPool.h"
#include "IPhysicalMemory.h"
#include "../KernelState.h"
//#include "../../architecture/x86/x86.h"

extern Maps maps;

static KernelMemoryManager g_kernelMemory(nullptr);
KernelMemoryManager* kernelMemory = &g_kernelMemory;

// Storage estático del pool MMIO — sin `new`, mismo patrón que los pools base.
static BitmapPageAllocator g_mmioAllocator;
static MemoryZone         g_mmioZone(VM_KERNEL_MMIO_START, VM_KERNEL_MMIO_END, &g_mmioAllocator);
static MmioPool           g_mmioPool("kernel-mmio", &g_mmioZone, nullptr);

// Storage estático del pool DMA — mismo patrón que MMIO.
static BitmapPageAllocator g_dmaAllocator;
static MemoryZone g_dmaZone(VM_KERNEL_DMA, VM_KERNEL_DMA_END, &g_dmaAllocator);
static MemoryPool g_dmaPool("kernel-dma", &g_dmaZone, nullptr, nullptr);

KernelMemoryManager::KernelMemoryManager(VirtualMemory* avm)
    : vm(avm), mmioPool(nullptr), dmaRegionCount(0), dmaPool(nullptr) {}

void KernelMemoryManager::initialize() {
    vm = virtualMemory;
    g_mmioAllocator.initialize(VM_VIRTUAL_KERNEL_MMIO, 0, maps.memoryPagination.bitMapKernelMmio);
    g_mmioPool.setArch(vm->getArch());
    mmioPool = &g_mmioPool;

    g_dmaAllocator.initialize(VM_VIRTUAL_KERNEL_DMA, 0, maps.memoryPagination.bitMapKernelDma);
    g_dmaPool.setPhys(vm->getPhysicalMemory());
    g_dmaPool.setArch(vm->getArch());
    dmaPool = &g_dmaPool;
    dmaRegionCount = 0;
}

void KernelMemoryManager::enableConcurrency() {
    g_mmioAllocator.enableConcurrency();
    g_dmaAllocator.enableConcurrency();
}

KernelPagePool* KernelMemoryManager::createPool(u32 pages) {
    KernelPagePool* pool = new KernelPagePool(pages);
    pools.add(pool);
    return pool;
}

DeviceMemory* KernelMemoryManager::createDeviceMemory(u32 phys, u32 size, const char* name) {
    DeviceMemory* dev = new DeviceMemory(mmioPool, phys, size, name);
    //DeviceMemory* dev = new DeviceMemory(mmioPool, phys, size, WM_PG_CACHE_DISABLED);
    dev->map();
    devices.add(dev);
    return dev;
}

u8* KernelMemoryManager::mapDeviceMemory(u32 phys, u32 size, const char* name) {
    DeviceMemory* dev = createDeviceMemory(phys, size, name);
    return dev ? (u8*) dev->virtualAddress() : 0;
}

u8* KernelMemoryManager::allocateDma(const char* name, u32 pages, u32* physOut) {
    if (!dmaPool || dmaRegionCount >= MAX_DMA_REGIONS) return nullptr;

    // Rango virtual contiguo en el DMA zone
    u32 virtIdx = g_dmaAllocator.allocatePages(pages);
    if (virtIdx == INVALID_PAGE_INDEX) return nullptr;
    u8* virt = (u8*)(VM_KERNEL_DMA + (u64)virtIdx * VM_PAGE_SIZE);

    // Paginas fisicas contiguas
    void* physBase = vm->getPhysicalMemory()->allocateContiguous(pages);
    if (!physBase) { g_dmaAllocator.freePages(virtIdx, pages); return nullptr; }

    // Mapear virt[i] -> phys[i] (ambas contiguas → 1 solo entry PRDT posible)
    u32 phys = (u32)(u64) physBase;
    for (u32 i = 0; i < pages; i++)
        vm->map(nullptr, virt + i * VM_PAGE_SIZE, (void*)(phys + i * VM_PAGE_SIZE), 0);

    dmaRegions[dmaRegionCount++] = { name, virt, phys, pages };
    if (physOut) *physOut = phys;
    return virt;
}

void KernelMemoryManager::freeDma(u8* virt) {
    for (int i = 0; i < dmaRegionCount; i++) {
        if (dmaRegions[i].virt != virt) continue;
        vm->getPhysicalMemory()->freeContiguous((void*)(u64) dmaRegions[i].phys,
                                                 dmaRegions[i].pages);
        g_dmaAllocator.freePages(
            (u32)((u64)virt - VM_KERNEL_DMA) / VM_PAGE_SIZE,
            dmaRegions[i].pages);
        for (int j = i; j < dmaRegionCount - 1; j++) dmaRegions[j] = dmaRegions[j+1];
        dmaRegionCount--;
        return;
    }
}
