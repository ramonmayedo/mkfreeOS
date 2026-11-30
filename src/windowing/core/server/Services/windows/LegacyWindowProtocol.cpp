#include "LegacyWindowProtocol.h"
#include "WindowService.h"

//Trace SRV-REQ del createObject flow — inactivo por default.
//#define MKF_TRACE_SRV_REQ 1
#ifdef MKF_TRACE_SRV_REQ
#include <conio.h>
#endif

#include "WirePayloads.h"
#include "../clipboard/ClipboardService.h"
#include "../debug/DebugEventBus.h"
#include <IWindowTransport.h>
#include "../WindowServer.h"    //eCommandServer enum
#include "../OutputQueue.h"     //sends van a conn->outputQueue
#include "../../WindowManager/WindowManager.h"
#include "../ClientConnection.h"
#include "../../HandleTable/HandleTable.h"
#include "../../Objects/IServerObject.h"
#include "../../Objects/WindowObject.h"
#include "../../Objects/TimerObject.h"
#include "../../Objects/SharedMemoryObject.h"
#include "../../Objects/ClipboardObject.h"
#include "../../Objects/DebugSubscriptionObject.h"
#include "../../Objects/DebugBufferObject.h"
#include "../../Objects/EventObject.h"
#include "../events/TimerServer.h"
#include "Window.h"
#include <basics/grect.h>
#include <basics/surface.h>
#include <basics/debugevent.h>
#include <time.h>          //getMonotonicMs para timestamp de debug events
#include <mkfreewire.h>
#include <commands.h>       //WindowCommandHeader

LegacyWindowProtocol::LegacyWindowProtocol(WindowService* svc, IWindowTransport* transport) {
    _service   = svc;
    _transport = transport;
}

void LegacyWindowProtocol::setToolBar(MainToolBar* tb) {
    _service->setToolBar(tb);
}

void LegacyWindowProtocol::execute(int clientFd, int command, int p1, int p2,
                                   const char* payload, int payloadLen) {
    (void) payloadLen;   //los handlers derivan tamano de p2 o del tipo
    switch (command) {
        case csCreateConnection: onCreateConnection(clientFd, payload, payloadLen); break;
        case csCreateObject:     onCreateObject    (clientFd, p1, p2, payload);      break;
        case csDestroyObject:    onDestroyObject   (clientFd, p1);                   break;
        case csCommandObject:    onCommandObject   (clientFd, p1, p2, payload);      break;
        case csInvalidateRect:   onInvalidateRect  (clientFd, p1, payload);          break;
        case csInvalidateRects:  onInvalidateRects (clientFd, p1, p2, payload);      break;
        case csWake:             onWake            (clientFd);                       break;
        //csDebugEmit deprecated: los eventos ahora viajan por SHM ring
        //(DebugBufferObject). Ver OBJECT_DEBUG_BUFFER en onCreateObject.
    }
}

void LegacyWindowProtocol::onWake(int fd) {
    //F6-incremental: via EventObject. Thread-safe: post() hace 1 send
    //contiguo de 28 B (< PIPE_BUF) — atomico bajo AF_LOCAL.
    Connection* conn = _service->clients()->findByFd(fd);
    if (conn && conn->eventObj) conn->eventObj->post(EVENT_WAKE, 0, 0);
}

void LegacyWindowProtocol::onCreateConnection(int fd, const char* payload,
                                              int payloadLen) {
    _service->createConnection(fd);
    Connection* conn = _service->clients()->findByFd(fd);
    if (!conn) {
        //Edge case: sin conn no hay queue — reply degradado, cliente notara error.
        mkfree_msg m = { csCreateConnection, 0, -1, 0 };
        _transport->send(fd, &m, sizeof(m));
        return;
    }

    //Handshake extendido: leer flags del cliente (default 0 si no vino payload).
    unsigned int flags = 0;
    if (payload && payloadLen >= (int) sizeof(HandshakeFlags)) {
        const HandshakeFlags* hs = (const HandshakeFlags*) payload;
        flags = hs->flags;
    }

    //1) EventObject — canal esEvent server→cliente. Siempre.
    EventObject* ev = new EventObject(conn->outputQueue);
    int eventHandle = conn->handles->addAuto(ev);
    ev->setHandle(eventHandle);
    conn->eventObj = ev;

    //2) ClipboardObject — pre-creado siempre. El cliente ya no envia csCreateObject(OBJECT_CLIPBOARD).
    ClipboardObject* clip = new ClipboardObject(fd, _service->clipboard());
    int clipHandle = conn->handles->addAuto(clip);

    //3) DebugSubscriptionObject — opcional segun flag. Si la app no lo pidio,
    //   handle=-1 (cliente sabe que no puede subscribir sin re-conectar).
    int debugSubHandle = -1;
    if (flags & HS_WANT_DEBUG_SUB) {
        DebugSubscriptionObject* sub =
            new DebugSubscriptionObject(fd, _service->debugBus());
        debugSubHandle = conn->handles->addAuto(sub);
    }

    //Reply: mkfree_msg{csCreateConnection, 0, eventHandle, sizeof(HandshakeReply)}
    //     + HandshakeReply{eventHandle, clipHandle, debugSubHandle}.
    //Buffer contiguo → 1 push atomico a la outputQueue.
    char buf[sizeof(mkfree_msg) + sizeof(HandshakeReply)];
    mkfree_msg* m = (mkfree_msg*) buf;
    m->mtype       = csCreateConnection;
    m->sender_pid  = 0;
    m->parameter1  = eventHandle;
    m->parameter2  = (int) sizeof(HandshakeReply);
    HandshakeReply* hr = (HandshakeReply*)(buf + sizeof(mkfree_msg));
    hr->eventHandle     = eventHandle;
    hr->clipboardHandle = clipHandle;
    hr->debugSubHandle  = debugSubHandle;
    extern WindowServer* windowServer;
    hr->screenWidth     = windowServer->maximizedRect.width();
    hr->screenHeight    = windowServer->maximizedRect.height();
    conn->outputQueue->push(buf, sizeof(buf));
}

//===== F2: onCreateObject / onDestroyObject =================================

void LegacyWindowProtocol::onCreateObject(int fd, int type, int payloadSize,
                                          const char* payload) {
    (void) payloadSize;   //el tamano se conoce por tipo — validacion futura
#ifdef MKF_TRACE_SRV_REQ
    klog("[SRV-REQ] onCreateObject type", type);
    klog("[SRV-REQ] onCreateObject fd", fd);
    klog("[SRV-REQ] onCreateObject payloadSize", payloadSize);
#endif
    switch (type) {
        case OBJECT_WINDOW: {
            //Payload = CreateWindowPayload ya leido por el reader thread.
            //El cliente creo el SHM y pasa la key; server hace attach.
            Connection* conn = _service->clients()->findByFd(fd);
#ifdef MKF_TRACE_SRV_REQ
            klog("[SRV-REQ] OBJECT_WINDOW conn found", conn ? 1 : 0);
#endif
            if (!payload || payloadSize < (int)sizeof(CreateWindowPayload)) {
#ifdef MKF_TRACE_SRV_REQ
                klog("[SRV-REQ] OBJECT_WINDOW payload REJECT", 0);
#endif
                WirePayloads::sendObjectCreated(conn ? conn->outputQueue : 0, -1, 0, 0);
                break;
            }
            const CreateWindowPayload* cwp = (const CreateWindowPayload*) payload;
            Grect rect(cwp->x, cwp->y, cwp->w, cwp->h);
#ifdef MKF_TRACE_SRV_REQ
            klog("[SRV-REQ] OBJECT_WINDOW pre-createWindow shmKey", cwp->keyShared);
#endif
            CreateWindowResult r = _service->createWindow(fd, rect,
                                       cwp->keyShared, cwp->shmBytes);
#ifdef MKF_TRACE_SRV_REQ
            klog("[SRV-REQ] OBJECT_WINDOW post-createWindow wid", r.wid);
#endif
            //Registrar el handle (F1: externalId == wid — closeAll libera).
            if (conn) {
                Window* win = _service->windowManager()->findById(r.wid);
                if (win) {
                    //Envolver el shmid en su propio IServerObject refcounted.
                    //WindowObject lo posee — release() en su destroy() dispara
                    //shmctl(IPC_RMID) cuando la ultima ref cae (fixea leak).
                    SharedMemoryObject* shm = new SharedMemoryObject(r.keyShared);
                    conn->handles->add(r.wid, new WindowObject(win, _service, shm));
                }
            }
            WindowCreatedPayload wpayload = {
                (int) r.sharedPtr,
                r.usableWidth, r.usableHeight, r.stride
            };
            OutputQueue* out = conn ? conn->outputQueue : 0;
            WirePayloads::sendObjectCreated(out, r.wid, &wpayload, sizeof(wpayload));
            break;
        }
        case OBJECT_TIMER: {
            //Payload = CreateTimerPayload ya leido.
            if (!payload) return;
            const CreateTimerPayload* p = (const CreateTimerPayload*) payload;
            int tid = _service->createTimer(p->wid, p->intervalMs, p->periodic != 0);
            Connection* conn = _service->clients()->findByFd(fd);
            OutputQueue* out  = conn ? conn->outputQueue : 0;
            if (tid < 0) {
                WirePayloads::sendObjectCreated(out, -1, 0, 0);
                return;
            }
            if (conn) {
                extern WindowServer* windowServer;
                conn->handles->add(tid, new TimerObject(tid, windowServer->timerServer));
            }
            WirePayloads::sendObjectCreated(out, tid, 0, 0);
            break;
        }
        case OBJECT_CLIPBOARD: {
            //Clipboard singleton — cada cliente obtiene un handle propio que
            //apunta al mismo ClipboardService. Handle auto-asignado (no hay id
            //natural). Cleanup automatico via ClipboardObject::destroy →
            //_svc->onClientDisconnect(_fd) al closeAll de la HandleTable.
            Connection* conn = _service->clients()->findByFd(fd);
            if (!conn) return;
            ClipboardObject* clip = new ClipboardObject(fd, _service->clipboard());
            int handle = conn->handles->addAuto(clip);
            WirePayloads::sendObjectCreated(conn->outputQueue, handle, 0, 0);
            break;
        }
        case OBJECT_DEBUG_SUBSCRIPTION: {
            //Subscription singleton-per-cliente al DebugEventBus. Cleanup
            //automatico via DebugSubscriptionObject::destroy → bus->
            //onClientDisconnect(_fd) al closeAll de la HandleTable.
            Connection* conn = _service->clients()->findByFd(fd);
            if (!conn) return;
            DebugSubscriptionObject* sub =
                new DebugSubscriptionObject(fd, _service->debugBus());
            int handle = conn->handles->addAuto(sub);
            WirePayloads::sendObjectCreated(conn->outputQueue, handle, 0, 0);
            break;
        }
        case OBJECT_DEBUG_BUFFER: {
            //App creo un SHM ring y nos pasa {shmkey, capacity, slotSize}.
            //Payload = CreateDebugBufferPayload ya leido por el reader.
            Connection* conn = _service->clients()->findByFd(fd);
            if (!conn || !payload) return;
            const CreateDebugBufferPayload* p = (const CreateDebugBufferPayload*) payload;
            DebugBufferObject* buf =
                new DebugBufferObject(fd, p->shmkey, p->capacity, p->slotSize,
                                      conn->cid, _service->debugBus(),
                                      _service->shmService());
            int handle = conn->handles->addAuto(buf);
            WirePayloads::sendObjectCreated(conn->outputQueue, handle, 0, 0);
            break;
        }
    }
}

void LegacyWindowProtocol::onDestroyObject(int fd, int handle) {
    //Cierra el handle si pertenece al cliente. WindowObject/TimerObject::
    //destroy() libera el recurso subyacente via svc/ts. Ownership check gratis.
    Connection* conn = _service->clients()->findByFd(fd);
    if (conn) conn->handles->close(handle);
}

//===== F3: onCommandObject — ioctl-style para configuracion ===============
//Sustituye onShowWindows/onResizeWindow/onResizeCommit/onSetOpacity/
//onSetCaption/onSetIconPath. El switch por opcode vive en WindowObject::
//command() — este handler solo demultiplexa por handle y delega.
void LegacyWindowProtocol::onCommandObject(int fd, int handle, int payloadSize,
                                           const char* payload) {
    //Cap defensivo: 64 KB del clipboard cache + overhead del header + wid.
    //Payloads pequeños (opacity/seq/captions) usan una fraccion.
    static const int MAX_CMD_PAYLOAD = 64 * 1024 + 32;
    if (!payload ||
        payloadSize < (int) sizeof(WindowCommandHeader) ||
        payloadSize > MAX_CMD_PAYLOAD) return;

    Connection* conn = _service->clients()->findByFd(fd);
    IServerObject* obj = conn ? conn->handles->get(handle) : 0;
    if (obj) {
        const WindowCommandHeader* hdr = (const WindowCommandHeader*) payload;
        obj->command(hdr->opcode,
                     payload + sizeof(WindowCommandHeader),
                     payloadSize - (int) sizeof(WindowCommandHeader));
    }
}

void LegacyWindowProtocol::onInvalidateRect(int fd, int p1, const char* payload) {
    (void) fd;
    if (!payload) return;
    _service->invalidateRect(p1, *(Grect*) payload);
}

void LegacyWindowProtocol::onInvalidateRects(int fd, int wid, int count,
                                             const char* payload) {
    (void) fd;
    if (!payload || count <= 0 || count > 128) return;
    //Cast directo del buffer del reader — es un array contiguo de Grect.
    _service->invalidateRects(wid, (Grect*) payload, count);
}

//onDebugEmit eliminado: producer escribe eventos en su SHM ring propio y
//solo envia DEBUG_NOTIFY via csCommandObject. Ver DebugBufferObject.
