#ifndef EVENTDISPATCHER_H
#define EVENTDISPATCHER_H

#include "EventQueue.h"

class WindowServer;

// Thread dedicado que consume IEvent* de la cola y delega en
// WindowServer::dispatch(). No contiene lógica de routing propia.
class EventDispatcher {
public:
    EventDispatcher(EventQueue* q, WindowServer* s);

    static void* dispatchThreadEntry(void* arg);

private:
    void run();

    EventQueue*    _queue;
    WindowServer* _server;
};

#endif
