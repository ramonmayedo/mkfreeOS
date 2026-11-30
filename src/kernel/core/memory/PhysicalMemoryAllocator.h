#ifndef PHYSICALMEMORYALLOCATOR_H
#define PHYSICALMEMORYALLOCATOR_H

#include "IPhysicalMemory.h"
#include "IPageAllocator.h"

class PhysicalMemoryAllocator : public IPhysicalMemory {
public:
    PhysicalMemoryAllocator(IPageAllocator* allocator);

    void  initialize(u32 totalPages, u32 reservedPages, u8* bitmapMem) override;
    void* allocatePage()  override;
    void  freePage(void* addr) override;
    void* allocateContiguous(u32 count)         override;
    void  freeContiguous(void* addr, u32 count) override;
    u32   totalPages()    override;
    u32   usedPages()     override;

private:
    IPageAllocator* allocator;
};

#endif
