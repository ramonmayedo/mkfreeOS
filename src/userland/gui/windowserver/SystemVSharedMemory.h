#ifndef SYSTEMVSHAREDMEMORY_H
#define SYSTEMVSHAREDMEMORY_H

#include <Services/interface/ISharedMemory.h>
#include <Services/interface/ISharedMemoryService.h>

//Implementacion System V de ISharedMemory. Representa el attachment del
//servidor (resultado de shmat). detach() llama shmdt.
class SystemVSharedMemory : public ISharedMemory {
public:
    SystemVSharedMemory(int key, void* addr, int size);
    void* address() const override { return _addr; }
    int   size()    const override { return _size; }
    int   key()     const override { return _key; }
    void  detach()        override;
private:
    int   _key;
    void* _addr;
    int   _size;
};

//Fabrica System V. Cada llamada a create() hace shmget(IPC_PRIVATE) + shmat.
//attach() adjunta a un segmento existente (cliente-side). destroy() hace IPC_RMID.
class SystemVSharedMemoryService : public ISharedMemoryService {
public:
    ISharedMemory* create(int sizeBytes) override;
    ISharedMemory* attach(int key)       override;
    void           destroy(int key)      override;
};

#endif
