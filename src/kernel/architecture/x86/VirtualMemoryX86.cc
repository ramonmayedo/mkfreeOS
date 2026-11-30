#include "VirtualMemoryX86.h"

VirtualMemoryX86::VirtualMemoryX86() : dirPagesKernel((u32*)VM_KERNEL_PAGE_DIR) {}

void VirtualMemoryX86::initialize() {
    dirPagesKernel = (u32*) VM_KERNEL_PAGE_DIR;

    u32 pg0 = 0;
    u32 pg1 = VM_KERNEL_PAGE1;

    dirPagesKernel[0] = (pg0 | WM_PG_PRESENT | WM_PG_WRITE | WM_PG_4MB);
    dirPagesKernel[1] = (pg1 | WM_PG_PRESENT | WM_PG_WRITE | WM_PG_4MB);

    for (int i = 2; i < 1024; i++)
        dirPagesKernel[i] = (pg1 + (VM_PAGE_SIZE * i)) | (WM_PG_PRESENT | WM_PG_WRITE);

    u32 cr3Val = (u32) dirPagesKernel;
    asm volatile(
        "mov %0, %%cr3 \n"
        "mov %%cr4, %%eax \n"
        "or $0x00000010, %%eax \n"
        "mov %%eax, %%cr4 \n"
        "mov %%cr0, %%eax \n"
        "or $0x80000000, %%eax \n"
        "mov %%eax, %%cr0"
        :
        : "r"(cr3Val)
        : "eax");
}

void* VirtualMemoryX86::createAddressSpace(void *physPageDir, void *virtualPageDir) {
    u32 *dir = (u32*) virtualPageDir;
    for (int i = 0; i < 1024; i++) {
        if (i < 256 || i >= 768)
            dir[i] = dirPagesKernel[i];
        else
            dir[i] = 0;
    }
    AddressSpaceX86 *space = new AddressSpaceX86();
    space->pageDirectory        = (u32*) physPageDir;
    space->pageDirectoryVirtual = (u32*) virtualPageDir;
    return space;
}

void VirtualMemoryX86::destroyAddressSpace(void* addressSpace) {
    delete (AddressSpaceX86*) addressSpace;
}

void* VirtualMemoryX86::wrapAddressSpace(void *physDir, void *virtualDir) {
    AddressSpaceX86 *space = new AddressSpaceX86();
    space->pageDirectory        = (u32*) physDir;
    space->pageDirectoryVirtual = (u32*) virtualDir;
    return space;
}

bool VirtualMemoryX86::registerPageTable(
    void *addressSpace, void *virtualAddress,
    void *physTable,    void *virtualTable, u32 flags)
{
    AddressSpaceX86 *space = (AddressSpaceX86*) addressSpace;
    u32 indexDir = ((u32) virtualAddress) >> 22;
    u32 attribs  = WM_PG_PRESENT | WM_PG_WRITE | WM_PG_USER | flags;
    space->pageDirectory[indexDir]        = (((u32) physTable    & 0xFFFFF000) | attribs);
    space->pageDirectoryVirtual[indexDir] = (((u32) virtualTable & 0xFFFFF000) | attribs);
    u32 *table = (u32*) virtualTable;
    for (int i = 0; i < 1024; i++) table[i] = 0;
    return true;
}

bool VirtualMemoryX86::unregisterPageTable(void *addressSpace, void *virtualAddress)
{
    AddressSpaceX86 *space = (AddressSpaceX86*) addressSpace;
    u32 indexDir = ((u32) virtualAddress) >> 22;
    if ((space->pageDirectoryVirtual[indexDir] & WM_PG_PRESENT) == 0)
        return false;
    space->pageDirectory[indexDir]        = 0;
    space->pageDirectoryVirtual[indexDir] = 0;
    return true;
}

bool VirtualMemoryX86::mapKernelPage(void *virtualAddress, void *physicalAddress, u32 flags) {
    u32 indexDir = ((u32) virtualAddress) >> 22;
    if ((dirPagesKernel[indexDir] & WM_PG_PRESENT) == 0)
        return false;

    u32 *pageTable  = (u32*) (dirPagesKernel[indexDir] & 0xFFFFF000);
    u32  indexPage  = (((u32) virtualAddress & 0x003FF000) >> 12);
    u32  attributes = WM_PG_PRESENT | WM_PG_WRITE | flags;
    pageTable[indexPage] = (((u32) physicalAddress & 0xFFFFF000) | attributes);
    //Fase 4d: invlpg el virt tras remap. Sin esto, el TLB local puede conservar
    //el mapeo anterior (virt->phys_viejo), y writes/reads posteriores al mismo
    //virt van al phys equivocado hasta el próximo CR3 flush. Causa observada:
    //initializeKernelStack de tid nuevo escribia el frame al phys de un thread
    //recién muerto, y post-ctxsw el nuevo thread leía basura desde el phys
    //fresco -> #UD storm (ret popa 0x00000003). NO cubre TLB shootdown cross-CPU
    //(otros CPUs siguen con TLB stale hasta su próximo CR3 change).
    invalidatePage(virtualAddress);
    return true;
}

bool VirtualMemoryX86::unmapKernelPage(void *virtualAddress) {
    u32 indexDir = ((u32) virtualAddress) >> 22;
    if ((dirPagesKernel[indexDir] & WM_PG_PRESENT) == 0)
        return false;

    u32 *pageTable = (u32*) (dirPagesKernel[indexDir] & 0xFFFFF000);
    u32  indexPage = (((u32) virtualAddress & 0x003FF000) >> 12);
    pageTable[indexPage] = 0;
    //Ver comentario en mapKernelPage — mismo razonamiento aplica al unmap:
    //post-unmap el TLB puede conservar la entry, y translateAddress/pushes
    //verían mapping stale a phys ya freed.
    invalidatePage(virtualAddress);
    return true;
}

bool VirtualMemoryX86::mapUserPage(AddressSpaceX86 *space, void *virtualAddress,
                                    void *physicalAddress, u32 flags) {
    u32 *dirVirtual = space->pageDirectoryVirtual;
    u32  indexDir   = ((u32) virtualAddress) >> 22;

    if ((dirVirtual[indexDir] & WM_PG_PRESENT) == 0)
        return false;  // el manager debe llamar registerPageFrame primero

    u32 *pageTable = (u32*) (dirVirtual[indexDir] & 0xFFFFF000);
    u32  indexPage = (((u32) virtualAddress & 0x003FF000) >> 12);
    pageTable[indexPage] = (((u32) physicalAddress & 0xFFFFF000) | WM_PG_PRESENT | WM_PG_WRITE | WM_PG_USER | flags);
    //Ver comentario en mapKernelPage — invlpg local para evitar TLB stale.
    //Solo válido si el CR3 actual es el de `space`; si no, el CPU actual no
    //tiene esas entries cacheadas y el invlpg es noop. Suficiente para el
    //caso comun (mapping en la AS activa del thread llamador).
    invalidatePage(virtualAddress);
    return true;
}

bool VirtualMemoryX86::mapPage(void* addressSpace, void* virtualAddress,
                                void* physicalAddress, u32 flags) {
    if (addressSpace == nullptr)
        return mapKernelPage(virtualAddress, physicalAddress, flags);
    return mapUserPage((AddressSpaceX86*) addressSpace, virtualAddress, physicalAddress, flags);
}

bool VirtualMemoryX86::mapDevicePage(void* virtualAddress, void* physicalAddress) {
    return mapKernelPage(virtualAddress, physicalAddress, WM_PG_CACHE_DISABLED);
}

bool VirtualMemoryX86::unmapPage(void* addressSpace, void* virtualAddress) {
    if (addressSpace == nullptr)
        return unmapKernelPage(virtualAddress);

    AddressSpaceX86 *space = (AddressSpaceX86*) addressSpace;
    u32 *dirVirtual = space->pageDirectoryVirtual;
    u32  indexDir   = ((u32) virtualAddress) >> 22;
    if ((dirVirtual[indexDir] & WM_PG_PRESENT) == 0)
        return false;

    u32 *pageTable = (u32*) (dirVirtual[indexDir] & 0xFFFFF000);
    u32  indexPage = (((u32) virtualAddress & 0x003FF000) >> 12);
    pageTable[indexPage] = 0;
    //Invlpg local — misma logica que en mapUserPage.
    invalidatePage(virtualAddress);
    return true;
}

void* VirtualMemoryX86::translateAddress(void* addressSpace, void* virtualAddress) {
    u32 indexDir  = ((u32) virtualAddress) >> 22;
    u32 indexPage = (((u32) virtualAddress & 0x003FF000) >> 12);

    u32 *dir = (addressSpace == nullptr)
        ? dirPagesKernel
        : ((AddressSpaceX86*) addressSpace)->pageDirectoryVirtual;

    if ((dir[indexDir] & WM_PG_PRESENT) == 0)
        return nullptr;

    u32 *pageTable = (u32*) (dir[indexDir] & 0xFFFFF000);
    if ((pageTable[indexPage] & WM_PG_PRESENT) == 0)
        return nullptr;

    return (void*) (pageTable[indexPage] & 0xFFFFF000);
}

void VirtualMemoryX86::switchAddressSpace(void* addressSpace) {
    AddressSpaceX86 *space = (AddressSpaceX86*) addressSpace;
    u32 cr3 = (u32) space->pageDirectory;
    asm volatile("mov %0, %%cr3" : : "r"(cr3));
}

void VirtualMemoryX86::activateAddressSpace(void* handle) {
    u32 cr3 = (u32) handle;
    asm volatile("mov %0, %%cr3" : : "r"(cr3) : "memory");
}

void VirtualMemoryX86::activateKernelAddressSpace() {
    activateAddressSpace((void*) VM_KERNEL_PAGE_DIR);
}

void* VirtualMemoryX86::readActiveAddressSpace() {
    u32 val;
    asm volatile("mov %%cr3, %0" : "=r"(val));
    return (void*) val;
}

void VirtualMemoryX86::invalidatePage(void* virtualAddress) {
    asm volatile("invlpg (%0)" : : "r"(virtualAddress) : "memory");
}

void VirtualMemoryX86::cloneKernelMappings(void* addressSpace) {
    AddressSpaceX86 *space = (AddressSpaceX86*) addressSpace;
    u32 *dir = space->pageDirectoryVirtual;
    for (int i = 0;   i < 256;  i++) dir[i] = dirPagesKernel[i];
    for (int i = 768; i < 1024; i++) dir[i] = dirPagesKernel[i];
}

void VirtualMemoryX86::walkAddressSpace(void *addressSpace, IPageTableVisitor *visitor) {
    AddressSpaceX86 *space = (AddressSpaceX86*) addressSpace;
    u32 *dirV = space->pageDirectoryVirtual;
    u32 *dirP = space->pageDirectory;

    for (int i = 256; i < 768; i++) {
        if ((dirV[i] & WM_PG_PRESENT) == 0)
            continue;

        void *frameVirt = (void*) (dirV[i] & 0xFFFFF000);
        void *framePhys = (void*) (dirP[i] & 0xFFFFF000);

        u32 *pageTable = (u32*) frameVirt;
        for (int j = 0; j < 1024; j++) {
            if (pageTable[j] & WM_PG_PRESENT) {
                void *virtPage = (void*) ((u32(i) << 22) | (u32(j) << 12));
                void *physPage = (void*) (pageTable[j] & 0xFFFFF000);
                visitor->onPage(virtPage, physPage);
            }
        }
        visitor->onPageTable(framePhys, frameVirt);
    }
}
