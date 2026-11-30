#ifndef DEBUGSUBSCRIPTIONOBJECT_H
#define DEBUGSUBSCRIPTIONOBJECT_H
#include "IServerObject.h"

class DebugEventBus;

//Handle per-cliente a una suscripcion en el DebugEventBus singleton.
//Compone el bus (NOT owned). `command()` dispatch por eDebugOpcode:
//DEBUG_SUBSCRIBE (con DebugSubscribeMask payload) / DEBUG_UNSUBSCRIBE.
//`destroy()` invoca `bus->onClientDisconnect(_fd)` — reemplaza el cleanup
//explicito del clientReaderThread (mismo patron que ClipboardObject F4).
//
//Al subscribe, el bus envia EVENT_DEBUG_BUFFER_ADD por cada producer ya
//activo. Los bytes de los eventos viven en SHM ring propio del producer
//(DebugBufferObject) — el bus solo notifica ADD/REMOVE/TICK.
class DebugSubscriptionObject : public IServerObject {
public:
    DebugSubscriptionObject(int fd, DebugEventBus* bus);
    int  command(int opcode, const void* data, int size) override;
    const char* typeName() const override { return "debug-subscription"; }

protected:
    void destroy() override;

private:
    int            _fd;    //cliente propietario
    DebugEventBus* _bus;   //NOT owned (singleton compartido)
};

#endif
