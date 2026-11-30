#ifndef IDEBUGCLIENTTRANSPORT_H
#define IDEBUGCLIENTTRANSPORT_H
#include "debugevent.h"

//Contrato del transporte cliente-side del bus de debug. La API user-facing
//`Debug::` delega el envio de eventos a este interface — no sabe SI o COMO
//se serializan (socket AF_LOCAL al windowserver, loopback in-process,
//fake in-memory para tests, log a archivo, network, etc.).
//
//Simetria con el server: alli DebugEventBus delega en IDebugTransport.
//Aca `Debug::` delega en IDebugClientTransport. Bus y emitter ambos
//abstractos.
//
//El transporte se encarga de rellenar pid/tid/version y hacer el wire.
//El caller solo especifica canal/severidad/wid/flags + payload — 100%
//agnostico del transporte.
class IDebugClientTransport {
public:
    virtual ~IDebugClientTransport() {}

    //Emite un evento. `flags` bitfield eDebugEventFlag (0 = texto UTF-8;
    //defBinary = payload es struct binaria). payloadLen puede ser 0.
    //`payload` puede ser null si payloadLen == 0.
    virtual void emit(eDebugChannel channel, eDebugSeverity severity,
                      int windowId, uint16_t flags,
                      const void* payload, int payloadLen) = 0;
};

#endif
