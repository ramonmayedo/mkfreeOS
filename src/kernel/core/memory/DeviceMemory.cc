#include "DeviceMemory.h"
#include "MmioPool.h"
#include "VmConstants.h"

DeviceMemory::DeviceMemory(MmioPool* apool, u32 aphys, u32 asize, const char* aname)
    : pool(apool),
      physStart(aphys),
      virtStart(0),
      sizeBytes(asize),
      pages(0),
      name_(aname) {}

bool DeviceMemory::map() {
    pages     = (sizeBytes + VM_PAGE_SIZE - 1) / VM_PAGE_SIZE;
    virtStart = (u32) pool->mapDevice((void*) physStart, pages);
    //virtStart = (u32) pool->mapDevice((void*) physStart, pages, WM_PG_CACHE_DISABLED);
    return virtStart != 0;
}

void DeviceMemory::unmap() {
    if (virtStart == 0) return;
    pool->unmapDevice((void*) virtStart, pages);
    virtStart = 0;
}
