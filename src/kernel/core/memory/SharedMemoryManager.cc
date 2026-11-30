#include "SharedMemoryManager.h"
#include "SharedMemoryRegion.h"
#include "VirtualMemory.h"
#include "MemoryPool.h"
#include "VmConstants.h"
#include "../KernelState.h"
#include "../../architecture/arch.h"

extern Maps maps;
extern Arch arch;

// Storage estatico del pool "shared" — sin `new`.
static BitmapPageAllocator g_sharedAlloc;
static MemoryZone g_sharedZone(VM_USER_PAGE_SHARED, VM_USER_PAGE_SHARED_END, &g_sharedAlloc);
static MemoryPool g_sharedPool("shared", &g_sharedZone, nullptr, nullptr);

SharedMemoryManager::SharedMemoryManager(VirtualMemory* avm)
    : vm(avm), sharedPool(nullptr), nextId(1) {}

void SharedMemoryManager::initialize() {
    g_sharedAlloc.initialize(VM_VIRTUAL_SHARED, 0, maps.memoryPagination.bitMapSharedMemory);
    g_sharedPool.setPhys(vm->getPhysicalMemory());
    g_sharedPool.setArch(vm->getArch());
    vm->registerPool(&g_sharedPool);
    sharedPool = &g_sharedPool;
    //Reservar 0 como "invalid id" — userspace shmget trata id<=0 como error.
    nextId = 1;
}

void SharedMemoryManager::enableConcurrency() {
    g_sharedAlloc.enableConcurrency();
}

SharedMemoryRegion* SharedMemoryManager::create(int key, u32 size) {
    u32 pages = (size / VM_PAGE_SIZE) + ((size % VM_PAGE_SIZE) ? 1 : 0);
    if (pages == 0) pages = 1;
    u8* virt = sharedPool->allocatePages(pages);
    if (!virt) return nullptr;
    //Fix SMP (Fase 4d): fetchAdd atomico para evitar colision de id.
    u32 id = arch.atomic->fetchAdd(&nextId, 1);
    SharedMemoryRegion* r = new SharedMemoryRegion(this, id, key,
                                                    (u32) virt, pages);
    regions.add(r);
    return r;
}

//Fix SMP (Fase 4d): iteracion bajo batch lock — cuando otro CPU hace
//create/destroy la lista puede reorganizarse mientras iteramos.
SharedMemoryRegion* SharedMemoryManager::findById(u32 id) {
    regions.lock();
    List<SharedMemoryRegion*>& raw = regions.unlocked();
    SharedMemoryRegion* found = nullptr;
    int n = raw.count();
    for (int i = 0; i < n; i++) {
        SharedMemoryRegion* r = raw.getItem(i);
        if (r->id() == id && !r->isZombie()) { found = r; break; }
    }
    regions.unlock();
    return found;
}

SharedMemoryRegion* SharedMemoryManager::findByKey(int key) {
    if (key == 0) return nullptr;   //IPC_PRIVATE nunca coincide por key
    regions.lock();
    List<SharedMemoryRegion*>& raw = regions.unlocked();
    SharedMemoryRegion* found = nullptr;
    int n = raw.count();
    for (int i = 0; i < n; i++) {
        SharedMemoryRegion* r = raw.getItem(i);
        if (r->key() == key && !r->isZombie()) { found = r; break; }
    }
    regions.unlock();
    return found;
}

bool SharedMemoryManager::destroy(u32 id) {
    SharedMemoryRegion* r = findById(id);
    if (!r) return false;
    r->markZombie();
    regions.remove(r);
    //Si no habia mappings vivos, la Region no tiene quien la libere → hacerlo aqui.
    //Si habia mappings, sobrevive hasta el ultimo detach → release → destroy.
    if (r->refCount() == 0) r->destroy();
    return true;
}
