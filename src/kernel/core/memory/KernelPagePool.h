#ifndef KERNELPAGEPOOL_H
#define KERNELPAGEPOOL_H

#include "../../defines/types.h"

class MemoryPool;

class KernelPagePool {
public:
    KernelPagePool(u32 total);

    u8*  allocatePage();
    u8*  allocatePages(u32 count);
    void freePage(u8* addr);
    void freePages(u8* addr, u32 count);

    u32  usedPages();
    u32  totalPages();

private:
    u32          used;
    u32          total;
    MemoryPool* pagePool;
};

#endif
