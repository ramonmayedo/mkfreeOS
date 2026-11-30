#ifndef MEMORYPOOL_H
#define MEMORYPOOL_H

#include "MemoryZone.h"
#include "IPageAllocator.h"
#include "IPhysicalMemory.h"
#include "../../architecture/IArchVirtualMemory.h"

class MemoryPool {
public:
    MemoryPool(const char* name,
                MemoryZone* zone,
                IPhysicalMemory* phys,
                IArchVirtualMemory* arch);

    const char*  getName() const;
    MemoryZone* getZone();
    IPhysicalMemory*    getPhys() const { return phys; }
    IArchVirtualMemory* getArch() const { return arch; }
    void                setArch(IArchVirtualMemory* aarch) { arch = aarch; }
    void                setPhys(IPhysicalMemory*    aphys) { phys = aphys; }

    u8*  allocatePage();
    u8*  allocatePage(u32* physOut);
    u8*  allocatePages(u32 count);
    u8*  allocateZeroPage();
    u8*  allocateZeroPage(u32* physOut);
    u8*  allocateZeroPages(u32 count);
    int  freePage(u8* virt);
    int  freePages(u8* virt, u32 count);

private:
    const char*         name;
    MemoryZone*        zone;
    IPhysicalMemory*    phys;
    IArchVirtualMemory* arch;
};

#endif
