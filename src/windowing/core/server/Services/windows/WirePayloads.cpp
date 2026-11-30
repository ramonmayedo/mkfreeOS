#include "WirePayloads.h"
#include <memory.h>
#include <IWindowTransport.h>
#include "../OutputQueue.h"
#include "../WindowServer.h"    //esObjectCreated
#include <mkfreewire.h>

namespace WirePayloads {

bool recvExact(IWindowTransport* transport, int fd, void* buf, int bytes) {
    char* p = (char*) buf;
    int got = 0;
    while (got < bytes) {
        int r = transport->recv(fd, p + got, bytes - got);
        if (r <= 0) return false;
        got += r;
    }
    return true;
}

void sendObjectCreated(OutputQueue* out, int handle,
                       const void* payload, int payloadLen) {
    if (!out) return;
    if (payloadLen < 0) payloadLen = 0;
    //Buffer contiguo — 1 push atomico. Techo generoso para payloads pequenos
    //(WindowCreatedPayload = 20 B; los demas son 0).
    static const int MAX_PAYLOAD = 256;
    if (payloadLen > MAX_PAYLOAD) return;
    char buf[sizeof(mkfree_msg) + MAX_PAYLOAD];
    mkfree_msg* m = (mkfree_msg*) buf;
    m->mtype       = esObjectCreated;
    m->sender_pid  = 0;
    m->parameter1  = handle;
    m->parameter2  = payloadLen;
    if (payload && payloadLen > 0) {
        char* p = buf + sizeof(mkfree_msg);
        memcpy(p, payload, payloadLen);
    }
    out->push(buf, (int) sizeof(mkfree_msg) + payloadLen);
}

} //namespace WirePayloads
