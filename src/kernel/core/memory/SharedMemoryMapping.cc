#include "SharedMemoryMapping.h"
#include "SharedMemoryRegion.h"
#include "ProcessAddressSpace.h"
#include "VmConstants.h"
#include "../../architecture/IArchVirtualMemory.h"   //VM_KERNEL_PAGE_DIR

SharedMemoryMapping::SharedMemoryMapping(SharedMemoryRegion* region, ProcessAddressSpace* space)
    : _region(region), _space(space),
      _vaddr((void*) (region ? region->vStart() : 0)),
      _attached(false) {}

SharedMemoryMapping::~SharedMemoryMapping() {
    if (_attached) detach();
}

bool SharedMemoryMapping::attach() {
    if (_attached || !_region || !_space) return false;

    //Mapea cada pagina del sharedPool en el address space del caller.
    //El fisico se lee del kernel page directory (mismo patron que usaba
    //SharedMemoryManager::attach original antes del refactor).
    u32* dirPagesKernel = (u32*) VM_KERNEL_PAGE_DIR;
    u8*  vuser          = (u8*) _region->vStart();
    for (u32 i = 0; i < _region->sizePages(); i++, vuser += VM_PAGE_SIZE) {
        u32  idxDir  = ((u32) vuser) >> 22;
        u32* ptPhys  = (u32*) (dirPagesKernel[idxDir] & 0xFFFFF000);
        u32  idxPage = (((u32) vuser & 0x003FF000) >> 12);
        _space->mapPage(vuser, (u8*) ptPhys[idxPage]);
    }
    _region->retain();
    _attached = true;
    return true;
}

void SharedMemoryMapping::detach() {
    if (!_attached || !_region || !_space) return;
    u8* vuser = (u8*) _region->vStart();
    for (u32 i = 0; i < _region->sizePages(); i++, vuser += VM_PAGE_SIZE)
        _space->unmapPage(vuser);
    _attached = false;
    //release() al final: puede autodestruir la Region si zombie y refs→0.
    //Despues NO tocar _region.
    _region->release();
}
