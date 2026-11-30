#include "MemoryZone.h"
#include "VmConstants.h"
#include "../../core/score.h"
//#include "../../architecture/x86/x86.h"
extern KernelCore core;
//extern X86Components x86;

MemoryZone::MemoryZone(u32 amAddresStart, u32 amAddresEnd, IPageAllocator* aallocator)
    : mAddresStart(amAddresStart), mAddresEnd(amAddresEnd), allocator(aallocator) {}

u8* MemoryZone::getPageToMemoryZone() {
    u32 index = allocator->allocatePages(1);
    if (index == INVALID_PAGE_INDEX) return nullptr;
    return (u8*)(mAddresStart + index * VM_PAGE_SIZE);
}

u8* MemoryZone::getPageToMemoryZone(u32 countPages) {
    u32 index = allocator->allocatePages(countPages);
    if (index == INVALID_PAGE_INDEX) return nullptr;
    return (u8*)(mAddresStart + index * VM_PAGE_SIZE);
}

int MemoryZone::relasePageToMemoryZone(u8* addressMemory, u32 countPages) {
    u32 index = ((u32) addressMemory - mAddresStart) / VM_PAGE_SIZE;
    allocator->freePages(index, countPages);
    return 0;
}

int MemoryZone::relasePageToMemoryZone(u8* addressMemory) {
    if ((u32) addressMemory > mAddresEnd) {
        core.log.printf("releasePageVirtual() Esta fuera de la memoria virtual /n");
        //if (x86.log) x86.log->printf("releasePageVirtual() Esta fuera de la memoria virtual /n");
        return -1;
    }
    u32 index = ((u32) addressMemory - mAddresStart) / VM_PAGE_SIZE;
    allocator->freePages(index, 1);
    return 0;
}
