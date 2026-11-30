#include "DebugEventBus.h"
#include <IWindowTransport.h>
#include "../ClientConnection.h"
#include "../../Objects/EventObject.h"
#include <mkfreewire.h>

DebugEventBus::DebugEventBus(IWindowTransport* transport, ClientConnection* clients)
    : _transport(transport), _clients(clients) {}

DebugEventBus::~DebugEventBus() {
    for (int i = 0; i < _subscribers.count(); i++) {
        DebugSubscription* s = _subscribers.getItem(i);
        if (s) delete s;
    }
    _subscribers.clear();
    for (int i = 0; i < _producers.count(); i++) {
        DebugProducer* p = _producers.getItem(i);
        if (p) delete p;
    }
    _producers.clear();
}

DebugSubscription* DebugEventBus::findSub(int fd) const {
    for (int i = 0; i < _subscribers.count(); i++) {
        DebugSubscription* s = _subscribers.getItem(i);
        if (s && s->fd == fd) return s;
    }
    return 0;
}

DebugProducer* DebugEventBus::findProdByShmkey(int shmkey) const {
    for (int i = 0; i < _producers.count(); i++) {
        DebugProducer* p = _producers.getItem(i);
        if (p && p->shmkey == shmkey) return p;
    }
    return 0;
}

void DebugEventBus::postToFd(int fd, int kind, int p1, int p2) {
    if (!_clients) return;
    Connection* conn = _clients->findByFd(fd);
    if (conn && conn->eventObj) conn->eventObj->post(kind, p1, p2);
}

void DebugEventBus::postToFdWithPayload(int fd, int kind, int p1, int p2,
                                        const void* extra, int extraLen) {
    if (!_clients) return;
    Connection* conn = _clients->findByFd(fd);
    if (conn && conn->eventObj) {
        conn->eventObj->postWithPayload(kind, p1, p2, extra, extraLen);
    }
}

//---- subscribers -----------------------------------------------------------

void DebugEventBus::subscribe(int fd, unsigned int channelMask, unsigned int minSeverity) {
    if (fd < 0) return;
    DebugSubscription* existing = findSub(fd);
    if (existing) {
        existing->channelMask = channelMask;
        existing->minSeverity = minSeverity;
    } else {
        DebugSubscription* s = new DebugSubscription();
        s->fd          = fd;
        s->channelMask = channelMask;
        s->minSeverity = minSeverity;
        _subscribers.add(s);
    }
    //Catch-up burst: anunciar los rings ya existentes al nuevo subscriber.
    for (int i = 0; i < _producers.count(); i++) {
        DebugProducer* p = _producers.getItem(i);
        if (!p) continue;
        int extra[2] = { p->slotSize, p->pid };
        postToFdWithPayload(fd, EVENT_DEBUG_BUFFER_ADD, p->shmkey, p->capacity,
                            extra, sizeof(extra));
    }
}

void DebugEventBus::unsubscribe(int fd) {
    for (int i = 0; i < _subscribers.count(); i++) {
        DebugSubscription* s = _subscribers.getItem(i);
        if (s && s->fd == fd) {
            delete s;
            _subscribers.delet(i);
            return;
        }
    }
}

//---- producers -------------------------------------------------------------

void DebugEventBus::registerProducer(int fd, int shmkey, int capacity,
                                     int slotSize, int pid) {
    if (shmkey <= 0 || capacity <= 0 || slotSize <= 0) return;
    if (findProdByShmkey(shmkey)) return;   //idempotente
    DebugProducer* p = new DebugProducer();
    p->fd       = fd;
    p->shmkey   = shmkey;
    p->capacity = capacity;
    p->slotSize = slotSize;
    p->pid      = pid;
    _producers.add(p);
    //Anunciar a todos los subscribers.
    int extra[2] = { slotSize, pid };
    for (int i = 0; i < _subscribers.count(); i++) {
        DebugSubscription* s = _subscribers.getItem(i);
        if (s) postToFdWithPayload(s->fd, EVENT_DEBUG_BUFFER_ADD, shmkey,
                                   capacity, extra, sizeof(extra));
    }
}

void DebugEventBus::unregisterProducer(int shmkey) {
    for (int i = 0; i < _producers.count(); i++) {
        DebugProducer* p = _producers.getItem(i);
        if (!p || p->shmkey != shmkey) continue;
        //Anunciar remove antes de borrar (asi el viewer puede shmdt limpio).
        for (int j = 0; j < _subscribers.count(); j++) {
            DebugSubscription* s = _subscribers.getItem(j);
            if (s) postToFd(s->fd, EVENT_DEBUG_BUFFER_REMOVE, shmkey, 0);
        }
        delete p;
        _producers.delet(i);
        return;
    }
}

void DebugEventBus::onNotify(int shmkey) {
    for (int i = 0; i < _subscribers.count(); i++) {
        DebugSubscription* s = _subscribers.getItem(i);
        if (s) postToFd(s->fd, EVENT_DEBUG_TICK, shmkey, 0);
    }
}

void DebugEventBus::onClientDisconnect(int fd) {
    //Subscriber: quitar de la lista.
    unsubscribe(fd);
    //Producer: quitar cualquier ring que este fd tenga (por si murio sin
    //csDestroyObject explicito; normalmente DebugBufferObject::destroy
    //llama unregisterProducer, pero defensivo).
    for (int i = _producers.count() - 1; i >= 0; i--) {
        DebugProducer* p = _producers.getItem(i);
        if (p && p->fd == fd) {
            for (int j = 0; j < _subscribers.count(); j++) {
                DebugSubscription* s = _subscribers.getItem(j);
                if (s) postToFd(s->fd, EVENT_DEBUG_BUFFER_REMOVE, p->shmkey, 0);
            }
            delete p;
            _producers.delet(i);
        }
    }
}
