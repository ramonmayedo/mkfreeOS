#include "DebugSubscriptionObject.h"
#include "../Services/debug/DebugEventBus.h"
#include <basics/debugevent.h>   //DebugSubscribeMask
#include <mkfreewire.h>
#include <commands.h>            //eDebugOpcode

DebugSubscriptionObject::DebugSubscriptionObject(int fd, DebugEventBus* bus)
    : _fd(fd), _bus(bus) {}

int DebugSubscriptionObject::command(int opcode, const void* data, int size) {
    if (!_bus) return -1;
    switch (opcode) {
        case DEBUG_SUBSCRIBE: {
            //Default: todos los canales, todas las severidades. Cliente que
            //no envie payload obtiene esto (compat con debugSubscribe()
            //overload sin args).
            unsigned int mask = 0xFFFFFFFF;
            unsigned int sev  = 0;
            if (size == (int) sizeof(DebugSubscribeMask)) {
                const DebugSubscribeMask* m = (const DebugSubscribeMask*) data;
                mask = m->channelMask;
                sev  = m->minSeverity;
            }
            _bus->subscribe(_fd, mask, sev);
            return 0;
        }
        case DEBUG_UNSUBSCRIBE:
            _bus->unsubscribe(_fd);
            return 0;
    }
    return -1;
}

void DebugSubscriptionObject::destroy() {
    //Cleanup automatico via HandleTable::closeAll on disconnect.
    if (_bus) _bus->onClientDisconnect(_fd);
    delete this;
}
