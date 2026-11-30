#include "VirtualMemoryX64.h"
#include "../../core/memory/VirtualMemory.h"

void VirtualMemoryX64::initialize() {
    //Tablas permanentes en direcciones canonicas (identity mapped por los
    //hugepages iniciales de entry.asm que cubren 0-8MB).
    pml4Kernel = (u64*) X64_PML4;
    u64 *pdpt  = (u64*) X64_PDPT_BOOT;
    u64 *pd    = (u64*) X64_PD_BOOT;

    //Limpiar PML4, PDPT y PD
    for (int i = 0; i < 512; i++) { pml4Kernel[i] = 0; pdpt[i] = 0; pd[i] = 0; }

    //PML4[0] → PDPT (cubre la VA completa 0-512GB; usamos 0-4GB)
    pml4Kernel[0] = X64_PDPT_BOOT | PG64_PRESENT | PG64_WRITE;

    //PDPT[0] → PD en X64_PD_BOOT (cubre 0-1GB)
    pdpt[0] = X64_PD_BOOT | PG64_PRESENT | PG64_WRITE;

    //PD[0..3]: 4 hugepages 2MB, identity map 0-8MB
    //  PD[0]: 0x000000-0x1FFFFF (trampolin SMP, kernel code)
    //  PD[1]: 0x200000-0x3FFFFF (kernel data, tablas en 0x3FA000-0x3FF000)
    //  PD[2]: 0x400000-0x5FFFFF (zona de PT pages pre-asignadas)
    //  PD[3]: 0x600000-0x7FFFFF (zona de PT pages pre-asignadas)
    for (int i = 0; i < 4; i++)
        pd[i] = ((u64)i * 0x200000ULL) | PG64_PRESENT | PG64_WRITE | PG64_2MB;

    //PD[4..511]: punteros a PT pages pre-asignadas en 0x400000..0x5FB000.
    //  PD[4] → PT@0x400000 cubre virtual 0x800000-0x9FFFFF
    //  PD[i] → PT@(0x400000 + (i-4)*4096) cubre virtual (i*2MB) a ((i+1)*2MB - 1)
    //Las PT pages estan dentro del hugepage PD[2] (0x400000-0x5FFFFF), por lo que
    //son accesibles para escritura inmediatamente via identity map.
    for (int i = 4; i < 512; i++) {
        u64 ptPhys = 0x400000ULL + (u64)(i - 4) * 0x1000ULL;
        pd[i] = ptPhys | PG64_PRESENT | PG64_WRITE;
    }

    //Limpiar las PT pages para que empiecen vac?as (un page fault al acceder
    //a 0x800000+ antes de mapPage es la se?al correcta si algo falla).
    for (int i = 0; i < 508; i++) {
        u64 *pt = (u64*)(0x400000ULL + (u64)i * 0x1000ULL);
        for (int j = 0; j < 512; j++) pt[j] = 0;
    }

    //Recargar CR3 con el PML4 permanente
    asm volatile("mov %0, %%cr3" : : "r"((u64)X64_PML4) : "memory");
}

//Obtiene una entrada de la tabla `table` en el indice `idx`. Si no existe (P=0),
//asigna una pagina del pool del kernel, la instala y la devuelve limpia.
u64* VirtualMemoryX64::getOrAllocEntry(u64* table, u32 idx, u64 flags) {
    if (!(table[idx] & PG64_PRESENT)) {
        u64 *newPage = (u64*) virtualMemory->getKernelPagePool()->allocateZeroPage();
        if (!newPage) return nullptr;
        table[idx] = (u64)(uptr)newPage | flags | PG64_PRESENT;
    }
    return (u64*)(table[idx] & PG64_ADDR_MASK);
}

bool VirtualMemoryX64::mapKernelPage(void *va, void *pa, u64 flags) {
    u64 addr = (u64)(uptr) va;
    u32 pd_i = (u32) PD_IDX(addr);
    u32 pt_i = (u32) PT_IDX(addr);

    //Para el kernel (PDPT[0]), el PD esta en X64_PD_BOOT (accesible via PML4)
    u64 *pdpt = (u64*) X64_PDPT_BOOT;
    u64 *pd   = (u64*)(pdpt[0] & PG64_ADDR_MASK);

    //Entradas 0-3 son hugepages — no se pueden mapear a 4KB dentro de ellas
    if (pd_i < 4) return false;

    //Obtener PT: pd[pd_i] ya fue instalada en initialize() para 0-1GB
    if (!(pd[pd_i] & PG64_PRESENT)) return false;
    u64 *pt = (u64*)(pd[pd_i] & PG64_ADDR_MASK);

    pt[pt_i] = ((u64)(uptr) pa & PG64_ADDR_MASK) | PG64_PRESENT | PG64_WRITE | flags;
    invalidatePage(va);
    return true;
}

bool VirtualMemoryX64::unmapKernelPage(void *va) {
    u64 addr = (u64)(uptr) va;
    u32 pd_i = (u32) PD_IDX(addr);
    u32 pt_i = (u32) PT_IDX(addr);

    u64 *pdpt = (u64*) X64_PDPT_BOOT;
    u64 *pd   = (u64*)(pdpt[0] & PG64_ADDR_MASK);

    if (pd_i < 4 || !(pd[pd_i] & PG64_PRESENT)) return false;
    u64 *pt = (u64*)(pd[pd_i] & PG64_ADDR_MASK);

    pt[pt_i] = 0;
    invalidatePage(va);
    return true;
}

bool VirtualMemoryX64::mapUserPage(AddressSpaceX64 *space, void *va, void *pa, u64 flags) {
    u64 addr = (u64)(uptr) va;
    u32 pml4i = (u32) PML4_IDX(addr);
    u32 pdpti = (u32) PDPT_IDX(addr);
    u32 pdi   = (u32) PD_IDX(addr);
    u32 pti   = (u32) PT_IDX(addr);

    u64 uFlags = PG64_PRESENT | PG64_WRITE | PG64_USER;

    u64 *pdpt = getOrAllocEntry(space->pml4, pml4i, uFlags);
    if (!pdpt) return false;
    u64 *pd = getOrAllocEntry(pdpt, pdpti, uFlags);
    if (!pd) return false;
    u64 *pt = getOrAllocEntry(pd, pdi, uFlags);
    if (!pt) return false;

    pt[pti] = ((u64)(uptr) pa & PG64_ADDR_MASK) | uFlags | flags;
    invalidatePage(va);
    return true;
}

bool VirtualMemoryX64::mapPage(void* addressSpace, void* va, void* pa, u32 flags) {
    if (addressSpace == nullptr)
        return mapKernelPage(va, pa, (u64) flags);
    return mapUserPage((AddressSpaceX64*) addressSpace, va, pa, (u64) flags);
}

bool VirtualMemoryX64::mapDevicePage(void* va, void* pa) {
    //MMIO: mapear en la jerarquia del kernel con cache-disabled.
    //Puede necesitar allocar PD/PDPT nuevos si no existen (ej. PDPT[3] para MMIO > 3GB).
    u64 addr = (u64)(uptr) va;
    u32 pml4i = (u32) PML4_IDX(addr);
    u32 pdpti = (u32) PDPT_IDX(addr);
    u32 pdi   = (u32) PD_IDX(addr);
    u32 pti   = (u32) PT_IDX(addr);

    u64 kFlags = PG64_PRESENT | PG64_WRITE;

    u64 *pdpt = getOrAllocEntry(pml4Kernel, pml4i, kFlags);
    if (!pdpt) return false;
    u64 *pd = getOrAllocEntry(pdpt, pdpti, kFlags);
    if (!pd) return false;
    u64 *pt = getOrAllocEntry(pd, pdi, kFlags);
    if (!pt) return false;

    //Cache-Disabled (PCD = bit 4) para MMIO
    pt[pti] = ((u64)(uptr) pa & PG64_ADDR_MASK) | PG64_PRESENT | PG64_WRITE | (1ULL << 4);
    invalidatePage(va);
    return true;
}

bool VirtualMemoryX64::unmapPage(void* addressSpace, void* va) {
    if (addressSpace == nullptr)
        return unmapKernelPage(va);

    AddressSpaceX64 *space = (AddressSpaceX64*) addressSpace;
    u64 addr = (u64)(uptr) va;
    u32 pml4i = (u32) PML4_IDX(addr);
    u32 pdpti = (u32) PDPT_IDX(addr);
    u32 pdi   = (u32) PD_IDX(addr);
    u32 pti   = (u32) PT_IDX(addr);

    if (!(space->pml4[pml4i] & PG64_PRESENT)) return false;
    u64 *pdpt = (u64*)(space->pml4[pml4i] & PG64_ADDR_MASK);
    if (!(pdpt[pdpti] & PG64_PRESENT)) return false;
    u64 *pd = (u64*)(pdpt[pdpti] & PG64_ADDR_MASK);
    if (!(pd[pdi] & PG64_PRESENT)) return false;
    u64 *pt = (u64*)(pd[pdi] & PG64_ADDR_MASK);

    pt[pti] = 0;
    invalidatePage(va);
    return true;
}

void* VirtualMemoryX64::translateAddress(void* addressSpace, void* va) {
    u64 addr = (u64)(uptr) va;
    u32 pml4i = (u32) PML4_IDX(addr);
    u32 pdpti = (u32) PDPT_IDX(addr);
    u32 pdi   = (u32) PD_IDX(addr);
    u32 pti   = (u32) PT_IDX(addr);

    u64 *pml4 = (addressSpace == nullptr)
        ? pml4Kernel
        : ((AddressSpaceX64*) addressSpace)->pml4;

    if (!(pml4[pml4i] & PG64_PRESENT)) return nullptr;
    u64 *pdpt = (u64*)(pml4[pml4i] & PG64_ADDR_MASK);
    if (!(pdpt[pdpti] & PG64_PRESENT)) return nullptr;
    u64 *pd = (u64*)(pdpt[pdpti] & PG64_ADDR_MASK);
    if (!(pd[pdi] & PG64_PRESENT)) return nullptr;
    if (pd[pdi] & PG64_2MB)
        return (void*)((pd[pdi] & ~0x1FFFFFULL) | (addr & 0x1FFFFULL));
    u64 *pt = (u64*)(pd[pdi] & PG64_ADDR_MASK);
    if (!(pt[pti] & PG64_PRESENT)) return nullptr;
    return (void*)(uptr)(pt[pti] & PG64_ADDR_MASK);
}

void* VirtualMemoryX64::createAddressSpace(void *physPageDir, void *virtualPageDir) {
    u64 *pml4 = (u64*) virtualPageDir;
    for (int i = 0; i < 512; i++) pml4[i] = 0;
    //Copiar entradas del kernel (PML4[0] — compartidas por todos los procesos)
    pml4[0] = pml4Kernel[0];

    AddressSpaceX64 *space = new AddressSpaceX64();
    space->pml4     = pml4;
    space->pml4Phys = (u64)(uptr) physPageDir;
    return space;
}

void VirtualMemoryX64::destroyAddressSpace(void* addressSpace) {
    delete (AddressSpaceX64*) addressSpace;
}

void* VirtualMemoryX64::wrapAddressSpace(void *physDir, void *virtualDir) {
    AddressSpaceX64 *space = new AddressSpaceX64();
    space->pml4     = (u64*) virtualDir;
    space->pml4Phys = (u64)(uptr) physDir;
    return space;
}

bool VirtualMemoryX64::registerPageTable(void* addressSpace, void* virtualAddress,
                                          void* physTable, void* virtualTable, u32 flags)
{
    //En x64 las tablas intermedias se crean dinamicamente en mapPage.
    //Este metodo instala explicitamente un PT en el PD de un proceso.
    AddressSpaceX64 *space = (AddressSpaceX64*) addressSpace;
    u64 addr = (u64)(uptr) virtualAddress;
    u32 pdpti = (u32) PDPT_IDX(addr);
    u32 pdi   = (u32) PD_IDX(addr);

    u64 uFlags = PG64_PRESENT | PG64_WRITE | PG64_USER | (u64) flags;

    u64 *pdpt = getOrAllocEntry(space->pml4, PML4_IDX(addr), uFlags);
    if (!pdpt) return false;
    u64 *pd = getOrAllocEntry(pdpt, pdpti, uFlags);
    if (!pd) return false;

    pd[pdi] = ((u64)(uptr) physTable & PG64_ADDR_MASK) | uFlags;
    //Limpiar la tabla virtual para que no tenga basura
    u64 *vt = (u64*) virtualTable;
    for (int i = 0; i < 512; i++) vt[i] = 0;
    return true;
}

bool VirtualMemoryX64::unregisterPageTable(void* addressSpace, void* virtualAddress) {
    AddressSpaceX64 *space = (AddressSpaceX64*) addressSpace;
    u64 addr = (u64)(uptr) virtualAddress;
    u64 *pdpt = (u64*)(space->pml4[PML4_IDX(addr)] & PG64_ADDR_MASK);
    if (!pdpt) return false;
    u64 *pd = (u64*)(pdpt[PDPT_IDX(addr)] & PG64_ADDR_MASK);
    if (!pd) return false;
    pd[PD_IDX(addr)] = 0;
    return true;
}

void VirtualMemoryX64::switchAddressSpace(void* addressSpace) {
    AddressSpaceX64 *space = (AddressSpaceX64*) addressSpace;
    asm volatile("mov %0, %%cr3" : : "r"(space->pml4Phys) : "memory");
}

void VirtualMemoryX64::activateAddressSpace(void* handle) {
    u64 cr3 = (u64)(uptr) handle;
    asm volatile("mov %0, %%cr3" : : "r"(cr3) : "memory");
}

void VirtualMemoryX64::activateKernelAddressSpace() {
    asm volatile("mov %0, %%cr3" : : "r"((u64) X64_PML4) : "memory");
}

void* VirtualMemoryX64::readActiveAddressSpace() {
    u64 cr3;
    asm volatile("mov %%cr3, %0" : "=r"(cr3));
    return (void*)(uptr) cr3;
}

void VirtualMemoryX64::invalidatePage(void* va) {
    asm volatile("invlpg (%0)" : : "r"(va) : "memory");
}

void VirtualMemoryX64::cloneKernelMappings(void* addressSpace) {
    //Copiar PML4[0] del kernel al proceso (mapeos del kernel compartidos)
    AddressSpaceX64 *space = (AddressSpaceX64*) addressSpace;
    space->pml4[0] = pml4Kernel[0];
}

void VirtualMemoryX64::walkAddressSpace(void* addressSpace, IPageTableVisitor* visitor) {
    AddressSpaceX64 *space = (AddressSpaceX64*) addressSpace;
    u64 *pml4 = space->pml4;

    for (int pi = 0; pi < 512; pi++) {
        if (!(pml4[pi] & PG64_PRESENT)) continue;
        //Saltar PML4[0] del kernel (mapeos compartidos, no son del proceso)
        if (pi == 0) continue;
        u64 *pdpt = (u64*)(pml4[pi] & PG64_ADDR_MASK);
        for (int qi = 0; qi < 512; qi++) {
            if (!(pdpt[qi] & PG64_PRESENT)) continue;
            u64 *pd = (u64*)(pdpt[qi] & PG64_ADDR_MASK);
            for (int di = 0; di < 512; di++) {
                if (!(pd[di] & PG64_PRESENT)) continue;
                if (pd[di] & PG64_2MB) continue;   //hugepage — saltar
                u64 *pt = (u64*)(pd[di] & PG64_ADDR_MASK);
                void *ptPhys = (void*)(uptr)(pd[di] & PG64_ADDR_MASK);
                void *ptVirt = pt;
                for (int ti = 0; ti < 512; ti++) {
                    if (pt[ti] & PG64_PRESENT) {
                        u64 vb = ((u64)pi << 39) | ((u64)qi << 30) |
                                 ((u64)di << 21) | ((u64)ti << 12);
                        visitor->onPage((void*)(uptr)vb,
                                        (void*)(uptr)(pt[ti] & PG64_ADDR_MASK));
                    }
                }
                visitor->onPageTable(ptPhys, ptVirt);
            }
        }
    }
}
