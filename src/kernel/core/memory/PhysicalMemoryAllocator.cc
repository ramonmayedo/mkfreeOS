#include "PhysicalMemoryAllocator.h"
#include "VmConstants.h"

PhysicalMemoryAllocator::PhysicalMemoryAllocator(IPageAllocator* aallocator)
    : allocator(aallocator) {}

void PhysicalMemoryAllocator::initialize(u32 totalPages, u32 reservedPages, u8* bitmapMem) {
    allocator->initialize(totalPages, reservedPages, bitmapMem);
}

void* PhysicalMemoryAllocator::allocatePage() {
    u32 index = allocator->allocatePages(1);
    if (index == INVALID_PAGE_INDEX) return nullptr;
    return (void*)(index * VM_PAGE_SIZE);
}

void PhysicalMemoryAllocator::freePage(void* addr) {
    if (!addr) return;
    allocator->freePages((u32) addr / VM_PAGE_SIZE, 1);
}

void* PhysicalMemoryAllocator::allocateContiguous(u32 count) {
    u32 idx = allocator->allocatePages(count);
    if (idx == INVALID_PAGE_INDEX) return nullptr;
    return (void*)(idx * VM_PAGE_SIZE);
}

void PhysicalMemoryAllocator::freeContiguous(void* addr, u32 count) {
    if (!addr) return;
    allocator->freePages((u32)(u64) addr / VM_PAGE_SIZE, count);
}

u32 PhysicalMemoryAllocator::totalPages() { return allocator->totalPages(); }
u32 PhysicalMemoryAllocator::usedPages()  { return allocator->usedPages(); }
