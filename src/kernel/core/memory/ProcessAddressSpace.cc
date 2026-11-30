#include "ProcessAddressSpace.h"
#include "VirtualMemory.h"
#include "MemoryPool.h"
#include "UserMemoryPool.h"
#include "SharedMemoryMapping.h"
#include "VmConstants.h"

ProcessAddressSpace::ProcessAddressSpace(VirtualMemory* avm)
    : sharedMappings(new LockedList<SharedMemoryMapping*>()),
      vm(avm), _pageDirectory(nullptr), _pageDirectoryVirtual(nullptr),
      _nativeHandle(nullptr), _previousHandle(nullptr), userPool(nullptr),
      brkStart(0), brkCurrent(0), brkLimit(0) {
    //LockedList<T> se auto-inicializa via ctor default (no requiere
    //.initialize() explicito como el List<T> viejo).
}

ProcessAddressSpace::~ProcessAddressSpace() {
    //SHM ya desatachado en destroy(). sharedMappings == nullptr aqui.
}

//Fix SMP (Fase 4d): iteracion bajo batch lock.
SharedMemoryMapping* ProcessAddressSpace::findSharedMappingByAddr(void* addr) {
    if (!sharedMappings) return nullptr;
    sharedMappings->lock();
    List<SharedMemoryMapping*>& raw = sharedMappings->unlocked();
    SharedMemoryMapping* found = nullptr;
    int n = raw.count();
    for (int i = 0; i < n; i++) {
        SharedMemoryMapping* m = raw.getItem(i);
        if (m->vaddr() == addr) { found = m; break; }
    }
    sharedMappings->unlock();
    return found;
}

void ProcessAddressSpace::initialize() {
    // Guarda el handle previo para poder restaurarlo tras el setup del proceso.
    _previousHandle = vm->getCurrentAddressSpace();

    // Paso 1: crear page directory — copia mappings del kernel.
    // createAddressSpace escribe el handle fisico via out-param u32*; se guarda
    // en un temporal y se promueve a void* para storage neutral.
    u32 physTemp = 0;
    _pageDirectory = vm->createAddressSpace(&physTemp);
    _nativeHandle  = (void*) physTemp;

    // Paso 2: activar el nuevo espacio de direcciones (carga CR3 en x86)
    vm->activateAddressSpace(_nativeHandle);

    // Paso 3: allocar página virtual para las entradas virtuales del directorio
    _pageDirectoryVirtual = (u32*) vm->getKernelPagePool()->allocateZeroPage();

    // Paso 4: pool de usuario — encapsula mapeo/liberación de páginas del proceso.
    // Cap: todo el rango virtual de usuario (VM_USER_PAGE..VM_USER_PAGE_END).
    u32 totalUserPages = (VM_USER_PAGE_SHARED_END - VM_USER_PAGE) / VM_PAGE_SIZE;
    userPool = new UserMemoryPool(this, vm->getKernelPagePool(), totalUserPages);
}

bool ProcessAddressSpace::mapPage(void* virtualAddress, void* physicalAddress) {
    if (physicalAddress == nullptr)
        return userPool->allocatePage(virtualAddress);
    else
        return userPool->mapPage(virtualAddress, physicalAddress);
}

bool ProcessAddressSpace::unmapPage(void* virtualAddress) {
    return userPool->unmapPage(virtualAddress);
}

bool ProcessAddressSpace::mapFaultPage(void* virtualAddress) {
    if ((u32)virtualAddress <= VM_USER_PAGE || (u32)virtualAddress >= VM_USER_PAGE_SHARED_END)
        return false;
    return mapPage(virtualAddress);
}

void ProcessAddressSpace::destroy() {
    //SHM detach ANTES de freeAll: detach()->unmapPage() escribe en page tables;
    //freeAll() libera esas mismas pages dejando punteros colgantes.
    if (sharedMappings) {
        //Fix SMP (Fase 4d): removeFirst es atomico (bajo el lock interno).
        //Antes: getItem(0) + remove(m) — dos ops racy, un shmdt concurrente
        //podia invalidar el index.
        while (sharedMappings->count() > 0) {
            SharedMemoryMapping* m = sharedMappings->removeFirst();
            if (!m) break;
            m->detach();
            delete m;
        }
        delete sharedMappings;
        sharedMappings = nullptr;
    }
    userPool->freeAll();
    vm->getKernelPagePool()->freePage((u8*) _pageDirectory);
    vm->getKernelPagePool()->freePage((u8*) _pageDirectoryVirtual);
    _pageDirectoryVirtual = nullptr;
    _pageDirectory        = nullptr;
}

void ProcessAddressSpace::restorePrevious() {
    vm->activateAddressSpace(_previousHandle);
}

void* ProcessAddressSpace::nativeHandle()        { return _nativeHandle; }
u32*  ProcessAddressSpace::pageDirectory()       { return _pageDirectory; }
u32*  ProcessAddressSpace::pageDirectoryVirtual(){ return _pageDirectoryVirtual; }
UserMemoryPool* ProcessAddressSpace::getPool()   { return userPool; }

void ProcessAddressSpace::setBrk(u32 start, u32 limit) {
    brkStart = brkCurrent = start;
    brkLimit = limit;
}

void* ProcessAddressSpace::sbrk(int increment) {
    u32 old = brkCurrent;
    if (increment > 0) {
        u32 next = brkCurrent + (u32) increment;
        if (next > brkLimit || next < brkCurrent)   //overflow-safe
            return (void*) -1;
        brkCurrent = next;
    } else if (increment < 0) {
        u32 delta = (u32)(-increment);
        if (delta > (brkCurrent - brkStart))
            return (void*) -1;
        brkCurrent -= delta;
        //No liberamos paginas fisicas al shrink — la mayoria de allocators no
        //encoge; simplifica el codigo. TODO si presion de RAM lo justifica.
    }
    return (void*) old;
}
