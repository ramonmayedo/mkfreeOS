#ifndef EVENTOBJECT_H
#define EVENTOBJECT_H
#include "IServerObject.h"

class OutputQueue;

//Canal server→cliente unificado. Creado automaticamente en
//csCreateConnection y registrado en HandleTable del cliente. El handle
//se retorna al cliente en el reply del handshake — todas las notifications
//async subsequent llegan como esEvent(handle, payloadSize) con payload =
//EventHeader { kind, p1, p2 } + opcional extra.
//
//Sends van a la OutputQueue de la Connection — el writer thread por
//cliente drena y hace transport->send. No hay lock global en la ruta.
class EventObject : public IServerObject {
public:
    EventObject(OutputQueue* out);
    int  command(int opcode, const void* data, int size) override;
    const char* typeName() const override { return "event-queue"; }

    //Setter — el handle real se conoce tras addAuto en la HandleTable.
    void setHandle(int handle) { _handle = handle; }
    int  handle() const { return _handle; }

    //API interna llamada por deliver/clipboardservice/debugeventbus.
    //Cada llamada = 1 push atomico a la OutputQueue.
    void post(int kind, int p1, int p2);
    void postWithPayload(int kind, int p1, int p2,
                         const void* extra, int extraLen);

protected:
    void destroy() override { delete this; }

private:
    OutputQueue* _out;      //NOT owned — vive en Connection
    int          _handle;
};

#endif
