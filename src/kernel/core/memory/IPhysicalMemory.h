#ifndef IPHYSICALMEMORY_H
#define IPHYSICALMEMORY_H

#include "../../defines/types.h"

class IPhysicalMemory {
public:
    virtual void  initialize(u32 totalPages, u32 reservedPages, u8 *bitmap) = 0;
    virtual void* allocatePage() = 0;
    virtual void  freePage(void *addr) = 0;
    virtual void* allocateContiguous(u32 count) = 0;
    virtual void  freeContiguous(void* addr, u32 count) = 0;
    virtual u32   totalPages() = 0;
    virtual u32   usedPages()  = 0;
    virtual ~IPhysicalMemory() {}
};

#endif
