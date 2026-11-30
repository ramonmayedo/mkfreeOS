#ifndef KERNELMEMORYMANAGER_H
#define KERNELMEMORYMANAGER_H

#include "MemoryZone.h"
#include "MemoryRegion.h"
#include "KernelPagePool.h"
#include "MmioPool.h"
#include "DeviceMemory.h"
#include "../../defines/types.h"
#include "../../libs/collections/List.h"
#include "../../contracts/managers/IMemoryManagerPublic.h"

class VirtualMemory;
class MemoryPool;

struct DmaRegion {
    const char* name;
    u8*  virt;
    u32  phys;
    u32  pages;
};

class KernelMemoryManager : public IMemoryManagerPublic {
public:
    KernelMemoryManager(VirtualMemory* vm);
    void initialize();

    //Activa concurrent mode en g_mmioAllocator y g_dmaAllocator. Llamar
    //post arch.interrupt->initialize() — ver comentario en VirtualMemory.
    void enableConcurrency();

    DeviceMemory*   createDeviceMemory(u32 phys, u32 size, const char* name = nullptr);
    KernelPagePool* createPool(u32 pages);

    //IMemoryManagerPublic — API para drivers
    u8* mapDeviceMemory(u32 phys, u32 size, const char* name = nullptr) override;
    u8* allocateDma(const char* name, u32 pages, u32* physOut)          override;

    void freeDma(u8* virt);

    //Iteradores para observabilidad (sys/mem/device, sys/mem/pheap)
    int              deviceCount()  const { return devices.count(); }
    DeviceMemory*    deviceAt(int i)      { return devices.getItem(i); }
    int              dmaCount()     const { return dmaRegionCount; }
    const DmaRegion& dmaAt(int i)   const { return dmaRegions[i]; }
    int              poolCount()    const { return pools.count(); }
    KernelPagePool*  poolAt(int i)        { return pools.getItem(i); }

private:
    VirtualMemory* vm;
    MmioPool*      mmioPool;
    List<KernelPagePool*> pools;
    List<DeviceMemory*>   devices;

    static const int MAX_DMA_REGIONS = 32;
    DmaRegion  dmaRegions[MAX_DMA_REGIONS];
    int        dmaRegionCount;
    MemoryPool* dmaPool;
};

extern KernelMemoryManager* kernelMemory;

#endif
