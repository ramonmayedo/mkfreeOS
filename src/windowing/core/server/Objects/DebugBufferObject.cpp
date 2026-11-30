#include "DebugBufferObject.h"
#include "../Services/debug/DebugEventBus.h"
#include "../Services/interface/ISharedMemory.h"
#include "../Services/interface/ISharedMemoryService.h"
#include <mkfreewire.h>
#include <commands.h>   //DEBUG_NOTIFY

DebugBufferObject::DebugBufferObject(int fd, int shmkey, int capacity,
                                     int slotSize, int producerPid,
                                     DebugEventBus* bus,
                                     ISharedMemoryService* shmSvc)
    : _fd(fd), _shmkey(shmkey), _capacity(capacity), _slotSize(slotSize),
      _pid(producerPid), _bus(bus), _shmSvc(shmSvc), _mapping(0) {
    if (_shmkey > 0)
        _mapping = _shmSvc->attach(_shmkey);  //keepalive del segmento
    if (_bus) {
        _bus->registerProducer(_fd, _shmkey, _capacity, _slotSize, _pid);
    }
}

int DebugBufferObject::command(int opcode, const void* /*data*/, int /*size*/) {
    if (!_bus) return -1;
    switch (opcode) {
        case DEBUG_NOTIFY:
            _bus->onNotify(_shmkey);
            return 0;
    }
    return -1;
}

void DebugBufferObject::destroy() {
    if (_bus) _bus->unregisterProducer(_shmkey);
    if (_mapping) { _mapping->detach(); delete _mapping; _mapping = 0; }
    delete this;
}
