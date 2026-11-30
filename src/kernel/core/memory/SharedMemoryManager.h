#ifndef SHAREDMEMORYMANAGER_H
#define SHAREDMEMORYMANAGER_H

#include "MemoryZone.h"
#include "BitmapPageAllocator.h"
#include "../../libs/collections/List.h"
#include "../../libs/collections/LockedList.h"

class VirtualMemory;
class MemoryPool;
class SharedMemoryRegion;

//Namespace de zonas de memoria compartida. Contiene la lista de
//SharedMemoryRegion vivas y expone el CRUD (create/find/destroy).
//El attach/detach vive en SharedMemoryMapping — cada proceso lo hace via
//el dispatcher; el manager no toca address spaces directamente.
class SharedMemoryManager {
public:
    SharedMemoryManager(VirtualMemory* vm);
    void initialize();

    //Activa concurrent mode en g_sharedAlloc. Llamar post
    //arch.interrupt->initialize() — ver comentario en VirtualMemory.
    void enableConcurrency();

    SharedMemoryRegion* create   (int key, u32 size);
    SharedMemoryRegion* findById (u32 id);          //solo no-zombie
    SharedMemoryRegion* findByKey(int key);         //solo no-zombie
    bool                destroy  (u32 id);          //mark zombie + quita del namespace

    MemoryPool* pool() { return sharedPool; }       //expuesto para Region::destroy

    //Iteradores para observabilidad (sys/mem/shared).
    int                 regionCount() { return regions.count(); }
    SharedMemoryRegion* regionAt(int i)     { return regions.getItem(i); }

    //Llamado por SharedMemoryRegion::release() cuando refs llega a 0.
    //LockedList::remove() es no-op si la region ya fue sacada (ej. por destroy()).
    void removeRegion(SharedMemoryRegion* r) { regions.remove(r); }

private:
    VirtualMemory*                    vm;
    MemoryPool*                       sharedPool;
    //Fix SMP (Fase 4d): LockedList protege contra find/add/remove
    //concurrentes en distintos CPUs (shmget/shmdt paralelos).
    LockedList<SharedMemoryRegion*>   regions;
    //Fix SMP (Fase 4d): volatile + atomic fetchAdd para evitar dos
    //shmget concurrentes que obtengan el mismo id.
    volatile u32                       nextId;
};

#endif
