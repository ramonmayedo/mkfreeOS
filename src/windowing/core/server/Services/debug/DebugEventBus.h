#ifndef DEBUGEVENTBUS_H
#define DEBUGEVENTBUS_H
#include <basics/list.h>
#include <basics/debugevent.h>

class IWindowTransport;
class ClientConnection;

//Registry del debug bus. Tiene 2 listas:
//  - producers: apps que abrieron un DebugBufferObject (SHM ring propio).
//    Guardamos shmkey + capacity + slotSize + pid para poder anunciarlos
//    a subscribers nuevos (catch-up burst).
//  - subscribers: viewers que llamaron DEBUG_SUBSCRIBE.
//
//El bus NO copia bytes de eventos — los datos viven en el SHM de cada
//producer. El bus solo hace control: cuando un producer se registra,
//anuncia EVENT_DEBUG_BUFFER_ADD a subscribers; cuando el producer notify,
//anuncia EVENT_DEBUG_TICK. Ownership del SHM: producer crea, DebugBuffer
//Object del server hace shmat para keepalive, se libera en destroy.
//
//channelMask/minSeverity de las suscripciones se guardan por futuro, pero
//el filtrado real se hace client-side en el viewer (server no toca bytes).
struct DebugSubscription {
    int          fd;
    unsigned int channelMask;   //no se aplica hoy (filtro en viewer)
    unsigned int minSeverity;
};

struct DebugProducer {
    int fd;          //cliente owner del ring
    int shmkey;
    int capacity;
    int slotSize;
    int pid;         //para display en viewer
};

class DebugEventBus {
public:
    DebugEventBus(IWindowTransport* transport, ClientConnection* clients);
    ~DebugEventBus();

    //---- subscribers (viewers) ----
    //subscribe manda burst de EVENT_DEBUG_BUFFER_ADD para cada producer ya activo.
    void subscribe(int fd, unsigned int channelMask, unsigned int minSeverity);
    void unsubscribe(int fd);

    //---- producers (apps con SHM ring) ----
    //Invocados por DebugBufferObject en ctor/destroy.
    void registerProducer(int fd, int shmkey, int capacity, int slotSize, int pid);
    void unregisterProducer(int shmkey);

    //Producer llamo DEBUG_NOTIFY — broadcast tick a subscribers.
    void onNotify(int shmkey);

    //Limpia registros si el fd desaparecio (subscriber Y producer si fuera ambos).
    void onClientDisconnect(int fd);

private:
    void postToFd(int fd, int kind, int p1, int p2);
    void postToFdWithPayload(int fd, int kind, int p1, int p2,
                             const void* extra, int extraLen);

    IWindowTransport*         _transport;   //not owned (por compat — no se usa hoy)
    ClientConnection*        _clients;     //not owned — lookup del eventObj por fd
    Clist<DebugSubscription*> _subscribers;
    Clist<DebugProducer*>     _producers;
    DebugSubscription* findSub(int fd) const;
    DebugProducer*     findProdByShmkey(int shmkey) const;
};

#endif
