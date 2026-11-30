#ifndef VIRTUALMEMORY_X86_H
#define VIRTUALMEMORY_X86_H

#include "../IArchVirtualMemory.h"
#include "includes/VirtualMemoryTypes.h"

struct AddressSpaceX86 {
    u32 *pageDirectory;        // dirección física del page directory (para CR3)
    u32 *pageDirectoryVirtual; // dirección virtual (en kernel heap, para escritura SW)
};

class VirtualMemoryX86 : public IArchVirtualMemory {
public:
    VirtualMemoryX86();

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
    u32 *dirPagesKernel;

    bool mapKernelPage(void *virtualAddress, void *physicalAddress, u32 flags);
    bool unmapKernelPage(void *virtualAddress);
    bool mapUserPage(AddressSpaceX86 *space, void *virtualAddress,
                     void *physicalAddress, u32 flags);
};

#endif
