#include "EventObject.h"
#include <memory.h>
#include "../Services/OutputQueue.h"
#include "../Services/WindowServer.h"   //esEvent
#include <mkfreewire.h>
#include <basics/debugevent.h>          //MAX_DEBUG_PACKET

EventObject::EventObject(OutputQueue* out) : _out(out), _handle(-1) {}

int EventObject::command(int /*opcode*/, const void* /*data*/, int /*size*/) {
    //El cliente no comanda al EventObject por ahora.
    return -1;
}

void EventObject::post(int kind, int p1, int p2) {
    if (!_out) return;
    //Buffer contiguo (28 B) — 1 push atomico a la OutputQueue.
    char buf[sizeof(mkfree_msg) + sizeof(EventHeader)];
    mkfree_msg* m = (mkfree_msg*) buf;
    m->mtype       = esEvent;
    m->sender_pid  = 0;
    m->parameter1  = _handle;
    m->parameter2  = (int) sizeof(EventHeader);
    EventHeader* hdr = (EventHeader*)(buf + sizeof(mkfree_msg));
    hdr->kind = kind;
    hdr->p1   = p1;
    hdr->p2   = p2;
    _out->push(buf, sizeof(buf));
}

void EventObject::postWithPayload(int kind, int p1, int p2,
                                  const void* extra, int extraLen) {
    if (!_out) return;
    if (extraLen < 0) extraLen = 0;
    int payloadSize = (int) sizeof(EventHeader) + extraLen;
    //MAX_DEBUG_PACKET es el techo actual del extra data. Buffer stack
    //~4KB — el writer serializa por cliente asi que 1 push = 1 send atomico.
    static const int MAX_INLINE = MAX_DEBUG_PACKET;
    if (extraLen > MAX_INLINE) return;   //fuera de spec — descartar
    char buf[sizeof(mkfree_msg) + sizeof(EventHeader) + MAX_INLINE];
    int totalWire = (int) sizeof(mkfree_msg) + payloadSize;
    mkfree_msg* m = (mkfree_msg*) buf;
    m->mtype       = esEvent;
    m->sender_pid  = 0;
    m->parameter1  = _handle;
    m->parameter2  = payloadSize;
    EventHeader* hdr = (EventHeader*)(buf + sizeof(mkfree_msg));
    hdr->kind = kind;
    hdr->p1   = p1;
    hdr->p2   = p2;
    if (extra && extraLen > 0) {
        char* p = buf + sizeof(mkfree_msg) + sizeof(EventHeader);
        memcpy(p, extra, extraLen);
    }
    _out->push(buf, totalWire);
}
