#ifndef USERMEMORYPOOL_H
#define USERMEMORYPOOL_H

#include "../../defines/types.h"

class ProcessAddressSpace;
class MemoryPool;

class UserMemoryPool {
public:
    UserMemoryPool(ProcessAddressSpace* space, MemoryPool* pageTablePool, u32 total);

    bool allocatePage(void* vaddr);
    bool mapPage(void* vaddr, void* paddr);
    bool unmapPage(void* vaddr);            //desmapa SIN liberar la fisica
    void freePage(void* vaddr);
    void freeAll();

    u32 usedPages()  const { return used; }
    u32 totalPages() const { return total; }

private:
    ProcessAddressSpace* space;
    MemoryPool*          pageTablePool;
    u32                   used;
    u32                   total;

    bool mapInternal(void* vaddr, void* paddr, bool zero);
};

#endif
