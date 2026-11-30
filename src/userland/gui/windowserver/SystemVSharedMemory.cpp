#include "SystemVSharedMemory.h"
#include <sys/shm.h>

SystemVSharedMemory::SystemVSharedMemory(int key, void* addr, int size)
    : _key(key), _addr(addr), _size(size) {}

void SystemVSharedMemory::detach() {
    if (_addr) {
        shmdt(_addr);
        _addr = 0;
    }
}

ISharedMemory* SystemVSharedMemoryService::create(int sizeBytes) {
    int key = shmget(IPC_PRIVATE, sizeBytes, 0);
    if (key < 0) return 0;
    void* addr = shmat(key, 0, 0);
    if (addr == (void*)-1) {
        shmctl(key, IPC_RMID, 0);   //limpiar segmento si shmat falla
        return 0;
    }
    return new SystemVSharedMemory(key, addr, sizeBytes);
}

ISharedMemory* SystemVSharedMemoryService::attach(int key) {
    void* addr = shmat(key, 0, 0);
    if (addr == (void*)-1) return 0;
    return new SystemVSharedMemory(key, addr, 0);   //size desconocido en attach externo
}

void SystemVSharedMemoryService::destroy(int key) {
    if (key > 0)
        shmctl(key, IPC_RMID, 0);
}
