#include "MemoryPool.h"
#include "VmConstants.h"
#include "../../core/score.h"

extern KernelCore core;

MemoryPool::MemoryPool(const char* aname,
                         MemoryZone* azone,
                         IPhysicalMemory*    aphys,
                         IArchVirtualMemory* aarch)
    : name(aname),
      zone(azone),
      phys(aphys),
      arch(aarch) {}

const char*  MemoryPool::getName() const { return name; }
MemoryZone* MemoryPool::getZone()       { return zone; }

u8* MemoryPool::allocatePage() {
    // Devuelve la página mapeada SIN limpiar. Si necesitas memoria a cero, usa allocateZeroPage.
    u8* virt = zone->getPageToMemoryZone();
    if (!virt) return nullptr;
    u8* p = (u8*) phys->allocatePage();
    arch->mapPage(nullptr, virt, p, NOT_FLAGS);
    return virt;
}

u8* MemoryPool::allocatePage(u32* physOut) {
    // Devuelve la página mapeada SIN limpiar. Si necesitas memoria a cero, usa allocateZeroPage.
    u8* virt = zone->getPageToMemoryZone();
    if (!virt) return nullptr;
    u8* p = (u8*) phys->allocatePage();
    if (physOut) *physOut = (u32) p;
    arch->mapPage(nullptr, virt, p, NOT_FLAGS);
    return virt;
}

u8* MemoryPool::allocatePages(u32 count) {
    // Devuelve las páginas mapeadas SIN limpiar. Si necesitas memoria a cero, usa allocateZeroPages.
    u8* virt = zone->getPageToMemoryZone(count);
    if (!virt) return nullptr;
    u8* v = virt;
    for (u32 i = 0; i < count; i++, v += VM_PAGE_SIZE) {
        u8* p = (u8*) phys->allocatePage();
        arch->mapPage(nullptr, v, p, NOT_FLAGS);
    }
    return virt;
}

u8* MemoryPool::allocateZeroPage() {
    u8* virt = allocatePage();
    if (virt) core.memory.memset((char*) virt, 0, VM_PAGE_SIZE);
    return virt;
}

u8* MemoryPool::allocateZeroPage(u32* physOut) {
    u8* virt = allocatePage(physOut);
    if (virt) core.memory.memset((char*) virt, 0, VM_PAGE_SIZE);
    return virt;
}

u8* MemoryPool::allocateZeroPages(u32 count) {
    u8* virt = allocatePages(count);
    if (virt) core.memory.memset((char*) virt, 0, count * VM_PAGE_SIZE);
    return virt;
}

int MemoryPool::freePage(u8* virt) {
    void* p = arch->translateAddress(nullptr, virt);
    arch->unmapPage(nullptr, virt);
    if (p) phys->freePage(p);
    return zone->relasePageToMemoryZone(virt);
}

int MemoryPool::freePages(u8* virt, u32 count) {
    u8* v = virt;
    for (u32 i = 0; i < count; i++, v += VM_PAGE_SIZE) {
        void* p = arch->translateAddress(nullptr, v);
        arch->unmapPage(nullptr, v);
        if (p) phys->freePage(p);
    }
    return zone->relasePageToMemoryZone(virt, count);
}
