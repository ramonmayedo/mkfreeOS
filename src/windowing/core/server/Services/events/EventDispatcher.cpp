#include "EventDispatcher.h"
#include "../WindowServer.h"

EventDispatcher::EventDispatcher(EventQueue* q, WindowServer* s)
    : _queue(q), _server(s) {}

void* EventDispatcher::dispatchThreadEntry(void* arg) {
    ((EventDispatcher*) arg)->run();
    return 0;
}

void EventDispatcher::run() {
    do {
        IEvent* ev = _queue->popBlocking();
        if (!ev) continue;
        g_stateMutex->lock();
        _server->dispatch(ev);
        g_stateMutex->unlock();
        delete ev;
    } while (1);
}
