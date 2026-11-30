#include "KernelPagePool.h"
#include "VirtualMemory.h"
#include "MemoryPool.h"
#include "VmConstants.h"

KernelPagePool::KernelPagePool(u32 atotal)
    : used(0), total(atotal), pagePool(virtualMemory->getKernelPagePool()) {}

u8* KernelPagePool::allocatePage() {
    if (used >= total) return nullptr;
    u8* p = pagePool->allocatePage();
    if (p) used++;
    return p;
}

u8* KernelPagePool::allocatePages(u32 count) {
    if (used + count > total) return nullptr;
    u8* p = pagePool->allocatePages(count);
    if (p) used += count;
    return p;
}

void KernelPagePool::freePage(u8* addr) {
    pagePool->freePage(addr);
    if (used) used--;
}

void KernelPagePool::freePages(u8* addr, u32 count) {
    u8* v = addr;
    for (u32 i = 0; i < count; i++, v += VM_PAGE_SIZE)
        pagePool->freePage(v);
    if (used >= count) used -= count;
}

u32 KernelPagePool::usedPages()  { return used; }
u32 KernelPagePool::totalPages() { return total; }
