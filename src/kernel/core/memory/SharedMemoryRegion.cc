#include "SharedMemoryRegion.h"
#include "SharedMemoryManager.h"
#include "MemoryPool.h"
#include "VmConstants.h"
#include "../../architecture/arch.h"

extern Arch arch;

SharedMemoryRegion::SharedMemoryRegion(SharedMemoryManager* mgr,
                                       u32 id, int key, u32 vStart, u32 sizePages)
    : _mgr(mgr), _id(id), _key(key), _vStart(vStart), _sizePages(sizePages),
      _refs(0), _zombie(false) {}

SharedMemoryRegion::~SharedMemoryRegion() {}   //destroy() ya libero pages antes del delete

u32 SharedMemoryRegion::bytes() const {
    return _sizePages * VM_PAGE_SIZE;
}

//Fix SMP (Fase 4d): atomic increment.
void SharedMemoryRegion::retain() {
    arch.atomic->fetchAdd(&_refs, 1);
}

//Fix SMP (Fase 4d): fetchSub retorna el valor ANTERIOR al decremento.
//Si old == 1, el nuevo valor es 0 y somos los ultimos. Chequear _refs==0
//despues del decrement seria racy (otro CPU podria hacer retain despues).
void SharedMemoryRegion::release() {
    u32 old = arch.atomic->fetchSub(&_refs, 1);
    if (old == 1) {
        //Sacar del manager antes de destruir. Si ya fue sacado por
        //SharedMemoryManager::destroy(), remove() es no-op.
        if (_mgr) _mgr->removeRegion(this);
        destroy();
    }
}

void SharedMemoryRegion::destroy() {
    //freePages en el sharedPool: unmap del kernel + free fisicas + libera virt.
    if (_mgr && _mgr->pool())
        _mgr->pool()->freePages((u8*) _vStart, _sizePages);
    delete this;
}
