#ifndef MEMORYZONE_H
#define MEMORYZONE_H

#include "IPageAllocator.h"

class MemoryZone {
public:
    MemoryZone(u32 amAddresStart, u32 amAddresEnd, IPageAllocator* allocator);

    u8* getPageToMemoryZone();
    u8* getPageToMemoryZone(u32 countPages);
    int relasePageToMemoryZone(u8* addressMemory);
    int relasePageToMemoryZone(u8* addressMemory, u32 countPages);

    u32 getStart() const { return mAddresStart; }
    u32 getEnd()   const { return mAddresEnd; }

private:
    u32             mAddresStart;
    u32             mAddresEnd;
    IPageAllocator* allocator;
};

#endif
