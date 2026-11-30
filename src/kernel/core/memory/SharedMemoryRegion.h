#ifndef SHAREDMEMORYREGION_H
#define SHAREDMEMORYREGION_H
#include "../../defines/types.h"

class SharedMemoryManager;

//Recurso global de memoria compartida. Vive en SharedMemoryManager::regions.
//Un unico Region por zona; los procesos que la usen lo hacen a traves de
//SharedMemoryMapping (una por shmat). El refcount cuenta los mappings vivos.
//Cuando el manager marca zombie y no quedan mappings, la Region se libera.
//No hereda IProcessHandleObject — SHM no es un fd/stream.
class SharedMemoryRegion {
public:
    SharedMemoryRegion(SharedMemoryManager* mgr,
                       u32 id, int key, u32 vStart, u32 sizePages);
    ~SharedMemoryRegion();

    u32  id()        const { return _id; }
    int  key()       const { return _key; }
    u32  vStart()    const { return _vStart; }
    u32  sizePages() const { return _sizePages; }
    u32  bytes()     const;
    int  refCount()  const { return (int) _refs; }
    bool isZombie()  const { return _zombie; }
    void markZombie()      { _zombie = true; }

    //Fix SMP (Fase 4d): retain/release usan arch.atomic — safe cross-CPU.
    //release() detecta "last release" leyendo el valor ANTERIOR al
    //decremento (fetchSub retorna old). Chequear _refs==0 despues es racy.
    void retain();
    void release();        //decrementa atomic; si old==1 → destroy()
    void destroy();        //libera pages via sharedPool + delete this

private:
    SharedMemoryManager* _mgr;
    u32           _id;
    int           _key;
    u32           _vStart;
    u32           _sizePages;
    volatile u32  _refs;   //atomic via arch.atomic
    bool          _zombie;
};

#endif
