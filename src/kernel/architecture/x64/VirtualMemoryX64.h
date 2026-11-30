#ifndef VIRTUALMEMORY_X64_H
#define VIRTUALMEMORY_X64_H

#include "../IArchVirtualMemory.h"
#include "includes/VirtualMemoryTypes.h"

struct AddressSpaceX64 {
    u64 *pml4;         //direccion virtual del PML4 (para escritura SW)
    u64  pml4Phys;     //direccion fisica del PML4 (para CR3)
};

class VirtualMemoryX64 : public IArchVirtualMemory {
public:
    void  initialize() override;
    void* createAddressSpace(void *physPageDir, void *virtualPageDir) override;
    void  destroyAddressSpace(void* addressSpace) override;
    void* wrapAddressSpace(void *physDir, void *virtualDir) override;
    bool  registerPageTable(void* addressSpace, void* virtualAddress,
                            void* physTable, void* virtualTable, u32 flags) override;
    bool  unregisterPageTable(void* addressSpace, void* virtualAddress) override;
    bool  mapPage(void* addressSpace, void* virtualAddress,
                  void* physicalAddress, u32 flags) override;
    bool  mapDevicePage(void* virtualAddress, void* physicalAddress) override;
    bool  unmapPage(void* addressSpace, void* virtualAddress) override;
    void* translateAddress(void* addressSpace, void* virtualAddress) override;
    void  switchAddressSpace(void* addressSpace) override;
    void  activateAddressSpace(void* handle) override;
    void  activateKernelAddressSpace() override;
    void* readActiveAddressSpace() override;
    void  invalidatePage(void* virtualAddress) override;
    void  cloneKernelMappings(void* addressSpace) override;
    void  walkAddressSpace(void* addressSpace, IPageTableVisitor* visitor) override;

private:
    u64 *pml4Kernel;   //PML4 del kernel (virtual == fisico por identity map)

    //Obtiene o crea la entrada de nivel inferior en la jerarquia de tablas.
    //Si el nivel intermedio no existe, asigna una pagina nueva del pool del kernel.
    u64* getOrAllocEntry(u64* table, u32 idx, u64 flags);

    bool mapKernelPage(void *va, void *pa, u64 flags);
    bool unmapKernelPage(void *va);
    bool mapUserPage(AddressSpaceX64 *space, void *va, void *pa, u64 flags);
};

#endif
