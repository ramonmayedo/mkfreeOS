#include "MmioPool.h"
#include "VmConstants.h"

MmioPool::MmioPool(const char* aname, MemoryZone* azone, IArchVirtualMemory* aarch)
    : name(aname), zone(azone), arch(aarch) {}

const char* MmioPool::getName() const {
    return name;
}

void* MmioPool::mapDevice(void* physicalAddress, u32 pages) {
    u8* virt = zone->getPageToMemoryZone(pages);
    if (!virt) return nullptr;

    u8* phys = (u8*) physicalAddress;
    for (u32 i = 0; i < pages; i++)
        arch->mapDevicePage(virt + i * VM_PAGE_SIZE, phys + i * VM_PAGE_SIZE);
        //arch->mapPage(nullptr, virt + i * VM_PAGE_SIZE, phys + i * VM_PAGE_SIZE, WM_PG_CACHE_DISABLED);

    return virt;
}

bool MmioPool::unmapDevice(void* virtualAddress, u32 pages) {
    u8* virt = (u8*) virtualAddress;

    for (u32 i = 0; i < pages; i++)
        arch->unmapPage(nullptr, virt + i * VM_PAGE_SIZE);

    return zone->relasePageToMemoryZone(virt, pages) == 0;
}
