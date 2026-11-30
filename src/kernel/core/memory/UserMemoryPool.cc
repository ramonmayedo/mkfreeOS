#include "UserMemoryPool.h"
#include "ProcessAddressSpace.h"
#include "MemoryPool.h"
#include "VmConstants.h"
#include "../../architecture/IPageTableVisitor.h"
#include "../../core/score.h"

extern KernelCore core;

UserMemoryPool::UserMemoryPool(ProcessAddressSpace* aspace, MemoryPool* aPageTablePool, u32 atotal)
    : space(aspace), pageTablePool(aPageTablePool), used(0), total(atotal) {}

bool UserMemoryPool::allocatePage(void* vaddr)         { return mapInternal(vaddr, nullptr, true); }
bool UserMemoryPool::mapPage(void* vaddr, void* paddr) { return mapInternal(vaddr, paddr, false); }

bool UserMemoryPool::mapInternal(void* vaddr, void* paddr, bool zero) {
    if (used >= total) return false;

    IArchVirtualMemory* arch = pageTablePool->getArch();
    IPhysicalMemory*    phys = pageTablePool->getPhys();

    void* archSpace = arch->wrapAddressSpace(space->pageDirectory(),
                                             space->pageDirectoryVirtual());
    u8* p = paddr ? (u8*) paddr : (u8*) phys->allocatePage();
    if (!p) { arch->destroyAddressSpace(archSpace); return false; }

    if (!arch->mapPage(archSpace, vaddr, p, NOT_FLAGS)) {
        u32 framePhys;
        u8* frameVirt = pageTablePool->allocateZeroPage(&framePhys);
        arch->registerPageTable(archSpace, vaddr, (void*) framePhys, frameVirt, NOT_FLAGS);
        arch->mapPage(archSpace, vaddr, p, NOT_FLAGS);
    }
    if (zero)
        core.memory.memset((char*)((u32) vaddr & 0xFFFFF000), 0x0, VM_PAGE_SIZE);
    arch->destroyAddressSpace(archSpace);
    used++;
    return true;
}

void UserMemoryPool::freePage(void* vaddr) {
    IArchVirtualMemory* arch = pageTablePool->getArch();
    IPhysicalMemory*    phys = pageTablePool->getPhys();

    void* archSpace = arch->wrapAddressSpace(space->pageDirectory(),
                                             space->pageDirectoryVirtual());
    void* p = arch->translateAddress(archSpace, vaddr);
    arch->unmapPage(archSpace, vaddr);
    if (p) phys->freePage(p);
    arch->destroyAddressSpace(archSpace);
    if (used) used--;
}

//Variante de freePage sin liberar la pagina fisica. La usamos para SHM: la
//fisica pertenece al sharedPool y otros procesos pueden tenerla mapeada.
bool UserMemoryPool::unmapPage(void* vaddr) {
    IArchVirtualMemory* arch = pageTablePool->getArch();
    void* archSpace = arch->wrapAddressSpace(space->pageDirectory(),
                                             space->pageDirectoryVirtual());
    arch->unmapPage(archSpace, vaddr);
    arch->destroyAddressSpace(archSpace);
    if (used) used--;
    return true;
}

void UserMemoryPool::freeAll() {
    IArchVirtualMemory* arch = pageTablePool->getArch();

    struct Visitor : IPageTableVisitor {
        UserMemoryPool* self;
        void onPage(void*, void* physPage) override {
            self->pageTablePool->getPhys()->freePage(physPage);
        }
        void onPageTable(void*, void* virtTable) override {
            self->pageTablePool->freePage((u8*) virtTable);
        }
    } visitor;
    visitor.self = this;

    void* archSpace = arch->wrapAddressSpace(space->pageDirectory(),
                                             space->pageDirectoryVirtual());
    arch->walkAddressSpace(archSpace, &visitor);
    arch->destroyAddressSpace(archSpace);
    used = 0;
}
