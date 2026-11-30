#include "CClient.h"
#include <ClientObjects/Clipboard.h>
#include <ClientObjects/WindowSurface.h>
#include <interface/IClientShmService.h>
#include <interface/IClientRuntime.h>
#include <basics/surface.h>
#include <stdio.h>
#include <string.h>
#include <memory.h>
#include <mkfreewire.h>      //struct mkfree_msg
#include <commands.h>        //WindowCommandHeader / WINDOW_* / DEBUG_*
#include <time.h>            //getMonotonicMs para timestamps del ring

//Trace del client handshake — inactivo por default.
//#define MKF_TRACE_CCLIENT 1
#ifdef MKF_TRACE_CCLIENT
#include <conio.h>
#endif

CClient::CClient(IClientTransport* transport, IClientShmService* shmSvc,
                 IClientRuntime* runtime, unsigned int handshakeFlags)
    : _recvBufLen(0), _recvBufPos(0),
      _transport(transport), _shmSvc(shmSvc), _runtime(runtime), _clipboard(0),
      _eventHandle(-1), _clipboardHandle(-1), _debugSubHandle(-1),
      _screenWidth(800), _screenHeight(570),
      _debugBufHandle(-1), _ringPtr(0), _windowSeg(0), _slotBytes(0), _debugRingSeg(0),
      _ringShmkey(0), _ringCapacity(0), _ringSlotSize(0), _ringSeq(0) {
#ifdef MKF_TRACE_CCLIENT
    klog("[CCLIENT] ctor entry", 0);
#endif
    //Handshake extendido: cliente manda flags, server pre-crea EventObject
    //(siempre) + ClipboardObject (siempre) + DebugSubscriptionObject (si flag)
    //y devuelve TODOS los handles en un solo reply. Este es el UNICO sync
    //recv del cliente — se ejecuta antes de que exista ventana o eventos
    //async, sin race posible.
    mkfree_msg req = { csCreateConnection, 0, 0, sizeof(HandshakeFlags) };
    _transport->send(&req, sizeof(req));
#ifdef MKF_TRACE_CCLIENT
    klog("[CCLIENT] sent csCreateConnection", 0);
#endif
    HandshakeFlags hs = { handshakeFlags };
    _transport->send(&hs, sizeof(hs));
#ifdef MKF_TRACE_CCLIENT
    klog("[CCLIENT] sent HandshakeFlags", 0);
#endif

    mkfree_msg rx;
    bufferedRecv(&rx, sizeof(rx));
#ifdef MKF_TRACE_CCLIENT
    klog("[CCLIENT] recv reply mtype", (int) rx.mtype);
    klog("[CCLIENT] recv reply p1", rx.parameter1);
#endif
    _eventHandle = rx.parameter1;   //compat: parameter1 == eventHandle

    //Leer el HandshakeReply payload (20 bytes — incluye screenWidth/Height).
    HandshakeReply hr = { -1, -1, -1, 800, 570 };
    bufferedRecv(&hr, sizeof(hr));
#ifdef MKF_TRACE_CCLIENT
    klog("[CCLIENT] recv HandshakeReply eventH", hr.eventHandle);
    klog("[CCLIENT] recv HandshakeReply screenW", hr.screenWidth);
#endif
    _clipboardHandle = hr.clipboardHandle;
    _debugSubHandle  = hr.debugSubHandle;
    _screenWidth     = hr.screenWidth;
    _screenHeight    = hr.screenHeight;

    //Clipboard: construido con el handle ya pre-establecido — sin sync recv.
    _clipboard = new Clipboard(this, _shmSvc);
#ifdef MKF_TRACE_CCLIENT
    klog("[CCLIENT] ctor done", 0);
#endif
}

CClient::~CClient() {
    if (_windowSeg)    { _windowSeg->detach();    delete _windowSeg;    }
    if (_debugRingSeg) { _debugRingSeg->detach(); delete _debugRingSeg; }
    delete _clipboard;
    delete _transport;
}

WindowHandle CClient::createWindow(Grect rect) {
    WindowHandle out = { -1, 0 };

    //SHM con doble slot: [ShmWindowHeader 16B][Slot0][Slot1].
    //El server hace attach al key que le enviamos — protocolo completamente async.
    _slotBytes = _screenWidth * _screenHeight * 4;
    int shmBytes = (int) sizeof(ShmWindowHeader) + 2 * _slotBytes;
    _windowSeg = _shmSvc->create(shmBytes);
    if (!_windowSeg) return out;

    //Inicializar header: front=0 (Slot0 activo), slotBytes fijo.
    ShmWindowHeader* hdr = (ShmWindowHeader*) _windowSeg->data();
    hdr->front     = 0;
    hdr->slotBytes = _slotBytes;

    CreateWindowPayload cwp;
    cwp.x         = rect.x();
    cwp.y         = rect.y();
    cwp.w         = rect.width();
    cwp.h         = rect.height();
    cwp.keyShared = _windowSeg->key();
    cwp.shmBytes  = shmBytes;

    mkfree_msg create = { csCreateObject, 0, OBJECT_WINDOW, sizeof(CreateWindowPayload) };
    _transport->send(&create, sizeof(create));
    _transport->send(&cwp, sizeof(cwp));

    mkfree_msg reply;
    bufferedRecv(&reply, sizeof(reply));
    if ((int) reply.mtype != esObjectCreated || reply.parameter1 < 0) return out;
    int wid = reply.parameter1;

    WindowCreatedPayload payload;
    bufferedRecv(&payload, sizeof(payload));
    //pixels apunta al Slot0 (justo despues del header). El server hizo attach
    //y tambien salta el header para su ShmSurface. payload.sharedPtr es la
    //dir del server tras su attach — misma virt addr en mkfreeOS.
    int* pixels = (int*)((char*)_windowSeg->data() + sizeof(ShmWindowHeader));

    out.wid     = wid;
    out.surface = new WindowSurface(this, wid, pixels,
                                    payload.usableWidth, payload.usableHeight,
                                    payload.stride,
                                    (char*)_windowSeg->data(), _slotBytes);
    return out;
}

char* CClient::shmBase() const {
    return _windowSeg ? (char*)_windowSeg->data() : 0;
}

int CClient::shmSlotBytes() const {
    return _slotBytes;
}

void CClient::swapBuffer(int wid) {
    sendCommand(wid, WINDOW_SWAP_BUFFER, 0, 0);
}

void CClient::destroyWindow(int wid) {
    mkfree_msg m = { csDestroyObject, 0, wid, 0 };
    _transport->send(&m, sizeof(m));
}

void CClient::sendCommand(int handle, int opcode, const void* extra, int extraLen) {
    //F3: csCommandObject fire-and-forget. Buffer contiguo mkfree_msg+payload
    //en un unico send() — evita interleave con wake() del timer thread.
    if (extraLen < 0) extraLen = 0;
    int payloadSize = (int) sizeof(WindowCommandHeader) + extraLen;
    char buf2[sizeof(mkfree_msg) + 192];
    if (payloadSize > 192) return;   //defensivo
    mkfree_msg* m = (mkfree_msg*) buf2;
    m->mtype = csCommandObject; m->sender_pid = 0;
    m->parameter1 = handle; m->parameter2 = payloadSize;
    WindowCommandHeader* hdr = (WindowCommandHeader*)(buf2 + sizeof(mkfree_msg));
    hdr->opcode = opcode;
    if (extra && extraLen > 0)
        memcpy(buf2 + sizeof(mkfree_msg) + sizeof(WindowCommandHeader), extra, extraLen);
    _transport->send(buf2, (int)sizeof(mkfree_msg) + payloadSize);
}

void CClient::show(int wid) {
    sendCommand(wid, WINDOW_SHOW, 0, 0);
}

void CClient::invalidate(int wid, Grect& rect) {
    //Un unico send() — evita interleave con wake() del timer thread.
    char buf[sizeof(mkfree_msg) + sizeof(Grect)];
    mkfree_msg* m = (mkfree_msg*) buf;
    m->mtype = csInvalidateRect; m->sender_pid = 0;
    m->parameter1 = wid; m->parameter2 = sizeof(Grect);
    memcpy(buf + sizeof(mkfree_msg), &rect, sizeof(Grect));
    _transport->send(buf, (int)sizeof(buf));
}

void CClient::invalidateRects(int wid, const Grect* rects, int count) {
    if (count <= 0 || !rects) return;
    if (count > 128) count = 128;   //cap = limite del server; tambien acota el stack
    //Un unico send() — evita interleave con wake() del timer thread.
    //2064 B en stack — holgado en thread stack de 128 KB.
    int payloadBytes = count * (int) sizeof(Grect);
    char buf[sizeof(mkfree_msg) + 128 * sizeof(Grect)];
    mkfree_msg* m = (mkfree_msg*) buf;
    m->mtype = csInvalidateRects; m->sender_pid = 0;
    m->parameter1 = wid; m->parameter2 = count;
    memcpy(buf + sizeof(mkfree_msg), rects, payloadBytes);
    _transport->send(buf, (int)sizeof(mkfree_msg) + payloadBytes);
}

void CClient::setCaption(int wid, const char* caption) {
    if (!caption) return;
    sendCommand(wid, WINDOW_SET_CAPTION, caption, (int) strlen(caption));
    //ACK eliminado en F3 — fire-and-forget uniforme. Orden preservado por
    //el socket AF_LOCAL secuencial per-fd.
}

void CClient::setIconPath(int wid, const char* path) {
    if (!path) return;
    sendCommand(wid, WINDOW_SET_ICON, path, (int) strlen(path));
}

bool CClient::recvServerMsg(int* cmd, int* p1, int* p2) {
    //Primero drenar la queue anti-race del clipboard (mensajes bufferedos
    //mientras clipboardGetText esperaba su EVENT_CLIPBOARD_DATA).
    mkfree_msg rx;
    if (_clipboard && _clipboard->tryPopPending(&rx)) {
        *cmd = (int) rx.mtype;
        *p1  = rx.parameter1;
        *p2  = rx.parameter2;
        return true;
    }
    int n = bufferedRecv(&rx, sizeof(rx));
    if (n <= 0) return false;
    //F6-incremental: si es esEvent(handle=_eventHandle), desempaquetar
    //EventHeader (12 B) y retornar kind como cmd. Solo EVENT_CLICK_* migran
    //por ahora; el resto sigue el path directo abajo.
    if ((int) rx.mtype == esEvent && rx.parameter1 == _eventHandle) {
        EventHeader hdr = { 0, 0, 0 };
        int got = 0;
        int toRead = (int) sizeof(EventHeader);
        while (got < toRead) {
            int r = bufferedRecv(((char*) &hdr) + got, toRead - got);
            if (r <= 0) return false;
            got += r;
        }
        *cmd = hdr.kind;
        *p1  = hdr.p1;
        *p2  = hdr.p2;
        return true;
    }
    *cmd = (int) rx.mtype;
    *p1  = rx.parameter1;
    *p2  = rx.parameter2;
    return true;
}

bool CClient::recvSurfaceGeometry(SurfaceGeometry* geom) {
    if (!geom) return false;
    int n = bufferedRecv(geom, sizeof(*geom));
    return n > 0;
}

bool CClient::hasPendingMsg() const {
    //Fastpath: mensajes bufferedos por el anti-race del clipboard antes
    //que el socket (mismo orden que recvServerMsg consume).
    if (_clipboard && _clipboard->hasPending()) return true;
    //Sumar bytes en el buffer userspace + bytes en el kernel. Si ya se leyo
    //del kernel al buffer interno, available() del transport devolveria 0 aunque
    //haya bytes listos — hay que incluir _recvBufLen-_recvBufPos.
    int inBuf    = _recvBufLen - _recvBufPos;
    int inKernel = _transport->available();
    return inBuf + (inKernel > 0 ? inKernel : 0) >= (int) sizeof(mkfree_msg);
}

int CClient::createTimer(int wid, int intervalMs, bool periodic) {
    //F2: csCreateObject(OBJECT_TIMER) + CreateTimerPayload → esObjectCreated
    //con handle=tid en p1.
    mkfree_msg cmd = { csCreateObject, 0, OBJECT_TIMER, (int) sizeof(CreateTimerPayload) };
    CreateTimerPayload p = { wid, intervalMs, periodic ? 1 : 0 };
    _transport->send(&cmd, sizeof(cmd));
    _transport->send(&p, sizeof(p));
    mkfree_msg reply;
    bufferedRecv(&reply, sizeof(reply));
    if ((int) reply.mtype != esObjectCreated) return -1;
    return reply.parameter1;   //timerId asignado por el server (o -1 si fallo)
}

void CClient::sendResizeCommit(int wid, int seq) {
    sendCommand(wid, WINDOW_ACK_RESIZE, &seq, sizeof(seq));
}

void CClient::setOpacity(int wid, int opacity) {
    sendCommand(wid, WINDOW_SET_OPACITY, &opacity, sizeof(opacity));
}

void CClient::destroyTimer(int timerId) {
    mkfree_msg req = { csDestroyObject, 0, timerId, 0 };
    _transport->send(&req, sizeof(req));
}

void CClient::wake(int wid) {
    mkfree_msg m = { csWake, 0, wid, 0 };
    _transport->send(&m, sizeof(m));
}

//----- debug event bus ------------------------------------------------------

void CClient::debugSubscribe() {
    //Default: todos los canales + todas las severidades — comportamiento del
    //DebugViewer basico que quiere ver todo. Apps que solo quieren su nicho
    //(monitor de FPS, tracer de damage) usan el overload con mask.
    debugSubscribe(0xFFFFFFFF, dsvTrace);
}

void CClient::debugSubscribe(unsigned int channelMask, unsigned int minSeverity) {
    //Async: el DebugSubscriptionObject ya se pre-creo en el handshake si la
    //app pidio HS_WANT_DEBUG_SUB. Solo enviamos csCommandObject(DEBUG_SUBSCRIBE)
    //fire-and-forget. Sin sync recv → sin race con esEvent async.
    if (_debugSubHandle < 0) return;   //app no pidio HS_WANT_DEBUG_SUB
    DebugSubscribeMask mask = { channelMask, minSeverity };
    sendCommand(_debugSubHandle, DEBUG_SUBSCRIBE, &mask, sizeof(mask));
}

void CClient::debugUnsubscribe() {
    if (_debugSubHandle < 0) return;
    sendCommand(_debugSubHandle, DEBUG_UNSUBSCRIBE, 0, 0);
}

//IDebugClientTransport::emit — implementacion del transporte cliente-side.
//Fase SHM: el evento se escribe en el propio SHM ring del proceso — el server
//NO copia bytes. Al primer emit se crea el ring (shmget + csCreateObject
//OBJECT_DEBUG_BUFFER). Luego cada emit escribe DebugEvent + text en el
//siguiente slot, bumps producer_seq, y envia DEBUG_NOTIFY al server para
//que despierte a los subscribers via EVENT_DEBUG_TICK.
int CClient::bufferedRecv(void* buf, int size) {
    char* dst = (char*) buf;
    int got = 0;
    while (got < size) {
        int inBuf = _recvBufLen - _recvBufPos;
        if (inBuf > 0) {
            int take = inBuf < (size - got) ? inBuf : (size - got);
            memcpy(dst + got, _recvBuf + _recvBufPos, take);
            _recvBufPos += take;
            got += take;
            continue;
        }
        _recvBufPos = 0;
        _recvBufLen = _transport->recv(_recvBuf, sizeof(_recvBuf));
        if (_recvBufLen <= 0) { _recvBufLen = 0; return got > 0 ? got : _recvBufLen; }
    }
    return got;
}

void CClient::ensureDebugRing() {
    if (_debugBufHandle >= 0) return;   //ya inicializado
    const int capacity = 64;
    const int slotSize = 512;
    int totalSize = (int) sizeof(DebugRingHeader) + capacity * slotSize;

    _debugRingSeg = _shmSvc->create(totalSize);
    if (!_debugRingSeg) return;
    void* ptr    = _debugRingSeg->data();
    int shmkey   = _debugRingSeg->key();
    DebugRingHeader* h = (DebugRingHeader*) ptr;
    h->magic        = DEBUG_RING_MAGIC;
    h->capacity     = (unsigned int) capacity;
    h->slotSize     = (unsigned int) slotSize;
    h->producer_seq = 0;

    //csCreateObject(OBJECT_DEBUG_BUFFER, sizeof(CreateDebugBufferPayload)).
    CreateDebugBufferPayload payload = { shmkey, capacity, slotSize };
    mkfree_msg req = { csCreateObject, 0, OBJECT_DEBUG_BUFFER, sizeof(payload) };
    _transport->send(&req, sizeof(req));
    _transport->send(&payload, sizeof(payload));
    mkfree_msg reply;
    bufferedRecv(&reply, sizeof(reply));
    if ((int) reply.mtype != esObjectCreated || reply.parameter1 < 0) return;

    _debugBufHandle = reply.parameter1;
    _ringPtr        = ptr;
    _ringShmkey     = shmkey;
    _ringCapacity   = capacity;
    _ringSlotSize   = slotSize;
    _ringSeq        = 0;
}

void CClient::emit(eDebugChannel channel, eDebugSeverity severity,
                   int wid, uint16_t flags,
                   const void* payload, int payloadLen) {
    ensureDebugRing();
    if (_debugBufHandle < 0 || !_ringPtr) return;

    if (payloadLen < 0) payloadLen = 0;
    int maxText = _ringSlotSize - (int) sizeof(DebugEvent);
    if (payloadLen > maxText) {
        payloadLen = maxText;
        flags |= defTruncated;
    }

    DebugRingHeader* h = (DebugRingHeader*) _ringPtr;
    unsigned int seq  = h->producer_seq;
    int slot          = (int)(seq % (unsigned int) _ringCapacity);
    char* slotPtr = (char*) _ringPtr + sizeof(DebugRingHeader)
                    + slot * _ringSlotSize;

    DebugEvent* hdr = (DebugEvent*) slotPtr;
    hdr->version     = DEBUG_EVENT_VERSION;
    hdr->flags       = flags;
    hdr->channel     = (uint32_t) channel;
    hdr->severity    = (uint32_t) severity;
    hdr->pid         = _runtime->pid();
    hdr->tid         = _runtime->tid();
    hdr->windowId    = (int32_t) wid;
    hdr->timestampMs = getMonotonicMs();
    hdr->payloadLen  = (uint32_t) payloadLen;

    if (payloadLen > 0 && payload) {
        char* pDst = slotPtr + sizeof(DebugEvent);
        memcpy(pDst, payload, payloadLen);
    }
    //Publish slot: bump seq DESPUES de escribir. El viewer ve slots
    //completos porque solo hace read del slot < producer_seq.
    h->producer_seq = seq + 1;
    _ringSeq        = seq + 1;

    //Notify al server → broadcast EVENT_DEBUG_TICK a subscribers.
    sendCommand(_debugBufHandle, DEBUG_NOTIFY, 0, 0);
}

//----- clipboard (thin delegators) ------------------------------------------

void CClient::clipboardSetText(int wid, const char* text, int len) {
    _clipboard->setText(wid, text, len);
}
int CClient::clipboardGetText(int wid, char* outBuf, int maxLen) {
    return _clipboard->getText(wid, outBuf, maxLen);
}
void CClient::clipboardLost() {
    _clipboard->onLost();
}
