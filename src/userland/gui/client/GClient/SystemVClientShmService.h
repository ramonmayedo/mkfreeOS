#ifndef SYSTEMVCLIENTSHMSERVICE_H
#define SYSTEMVCLIENTSHMSERVICE_H
#include <interface/IClientShmService.h>
#include <sys/shm.h>

class SystemVClientSharedMemory : public IClientSharedMemory {
public:
    SystemVClientSharedMemory(int k, void* a) : _key(k), _addr(a) {}
    void* data()   override { return _addr; }
    int   key()    override { return _key;  }
    void  detach() override {
        if (_addr) { shmdt(_addr); _addr = 0; }
    }
private:
    int   _key;
    void* _addr;
};

class SystemVClientShmService : public IClientShmService {
public:
    IClientSharedMemory* create(int bytes) override {
        int key = shmget(IPC_PRIVATE, bytes, 0);
        if (key <= 0) return 0;
        void* addr = shmat(key, 0, 0);
        if (addr == (void*) -1) { shmctl(key, IPC_RMID, 0); return 0; }
        return new SystemVClientSharedMemory(key, addr);
    }
    IClientSharedMemory* attach(int key) override {
        void* addr = shmat(key, 0, 0);
        if (addr == (void*) -1) return 0;
        return new SystemVClientSharedMemory(key, addr);
    }
};

#endif
