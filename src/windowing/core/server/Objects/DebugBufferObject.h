#ifndef DEBUGBUFFEROBJECT_H
#define DEBUGBUFFEROBJECT_H
#include "IServerObject.h"

class DebugEventBus;
class ISharedMemory;
class ISharedMemoryService;

//Handle per-cliente al SHM ring de debug del producer. La app crea el SHM
//con shmget(IPC_PRIVATE) e inicializa DebugRingHeader; pasa el shmkey al
//server via csCreateObject(OBJECT_DEBUG_BUFFER, {shmkey,capacity,slotSize}).
//El server hace shmat para mantener el segmento vivo (keepalive: si el
//producer muere antes que los viewers, el kernel no borra hasta que todos
//shmdt) y compone SharedMemoryObject que en destroy() hace shmctl(RMID).
//
//command(DEBUG_NOTIFY) → bus->onNotify(shmkey) → broadcast EVENT_DEBUG_TICK
//a subscribers. Fire-and-forget.
class DebugBufferObject : public IServerObject {
public:
    DebugBufferObject(int fd, int shmkey, int capacity, int slotSize,
                      int producerPid, DebugEventBus* bus,
                      ISharedMemoryService* shmSvc);
    int  command(int opcode, const void* data, int size) override;
    const char* typeName() const override { return "debug-buffer"; }

protected:
    void destroy() override;

private:
    int                 _fd;         //cliente owner
    int                 _shmkey;
    int                 _capacity;
    int                 _slotSize;
    int                 _pid;
    DebugEventBus*        _bus;        //NOT owned (singleton)
    ISharedMemoryService* _shmSvc;    //NOT owned
    ISharedMemory*        _mapping;   //owned — server-side attachment (keepalive)
};

#endif
