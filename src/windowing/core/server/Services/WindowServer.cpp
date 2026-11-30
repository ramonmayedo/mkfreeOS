#include "WindowServer.h"
#include "../WindowSubsystem/WindowSubsystem.h"
#include "../WindowManager/WindowManager.h"
#include "../OverlayManager/OverlayManager.h"
#include "../OverlayManager/Overlay.h"
#include "../Objects/EventObject.h"
#include "../HandleTable/HandleTable.h"
#include "windows/WindowEventBus.h"
#include "windows/WindowService.h"
#include "debug/DebugEventBus.h"     //Fase H — cleanup on disconnect
#include "clipboard/ClipboardService.h" //cleanup on disconnect
#include "desktop/DesktopService.h"
#include "windows/LegacyWindowProtocol.h"
#include "windows/WirePayloads.h"              //recvExact para payload en reader
#include "input/KeyboardLayout.h"              //translate(keycode, mods) → codepoint
#include "interface/IInputContext.h"           //composer->input() para moveCursor
#include "OutputQueue.h"                       //writer thread drena OutputQueue
#include <IWindowTransport.h>                  //interface usada por threads (windowing/transport/)
#include <basics/surface.h>
#include "events/EventDispatcher.h"
#include "interface/ISynchronization.h"
#include "interface/IApplicationLauncher.h"
#include "events/TimerServer.h"
#include "desktop/MainToolBar.h"
#include "desktop/Desktop.h"
#include "desktop/Menu.h"
#include "windows/Window.h"
#include <unistd.h>
#include <stdio.h>
#include <string.h>
#include <memory.h>
#include <mkfreewire.h>

//Trace del server-side request path — inactivo por default. Habilitar
//el define para instrumentar (genera muchos logs).
//#define MKF_TRACE_SRV_REQ 1
#ifdef MKF_TRACE_SRV_REQ
#include <conio.h>
#endif

//Mutex global protegiendo dispatch/executeCommnd y las estructuras compartidas
//(windows, minWindows, composer, ...). El EventDispatcher, los per-client reader
//threads y el render thread compiten sobre el; todos deben tomarlo antes de
//tocar cualquier estado del server.
//Declarado en windowserver.h - sin static.
IMutex*           g_stateMutex = 0;
static ISynchronization* s_sync = 0;   //para acceptThread (file-scope, mismo TU)

//Forward decl (definido mas abajo).
static void* clientReaderThread(void* arg);
static void* acceptThread(void* arg);

WindowServer::WindowServer(IWindowTransport*    atransport,
                             KeyboardLayout*      akeyboardLayout,
                             WindowSubsystem*     asubsystem,
                             IWindowProtocol*     aprotocol,
                             ISynchronization*    sync,
                             IApplicationLauncher* launcher) {
    //Dependencias inyectadas por el composition root (main). NOT owned.
    transport      = atransport;
    keyboardLayout = akeyboardLayout;
    protocol       = aprotocol;
    _launcher      = launcher;
    g_stateMutex = sync->createMutex();
    s_sync       = sync;
    this->sync   = sync;
    mainToolBar    = 0;
    desktopService = 0;   //creado en onActivate tras el Desktop
    _mouseClicked  = false;

    //Cablear aliases a los internos del subsystem — asi threads externos y
    //onActivate acceden via windowServer->xxx() sin conocer el subsystem.
    eventBus         = asubsystem->eventBus();
    windowManager    = asubsystem->windowManager();
    overlayManager   = asubsystem->overlayManager();
    composer         = asubsystem->composer();
    eventQueue       = asubsystem->eventQueue();
    timerServer      = asubsystem->timerServer();
    clientConnection = asubsystem->clientConnection();
    service          = asubsystem->service();

    //EventDispatcher — consumidor unico de eventQueue. Vive en el core
    //porque no depende de plataforma; solo de this + eventQueue.
    //El productor (EventServer, reader de mouse/keyboard) vive en la
    //composition root — main.cpp lo construye y arranca sus threads.
    eventDispatcher = new EventDispatcher(eventQueue, this);
}

//===== Listener + accept thread + per-client reader ==========================

void WindowServer::setupListener() {
    //Arranca el accept loop. El bind+listen del transport lo hace la
    //composition root ANTES de llamar aca (main.cpp: transport->listenAt(...)) —
    //el server no conoce la direccion. El accept thread lee el transport
    //via extern windowServer (no maneja fd de escucha directamente).
    s_sync->spawnDetached(acceptThread, 0);
}

extern WindowServer* windowServer;

static void* acceptThread(void* arg) {
    (void) arg;
    IWindowTransport* t = windowServer->transport;
    int iter = 0;
    while (true) {
#ifdef MKF_TRACE_SRV_REQ
        klog("[SRV-REQ] acceptThread iter", iter++);
        klog("[SRV-REQ] pre acceptOne", 0);
#endif
        int clientFd = t->acceptOne();
#ifdef MKF_TRACE_SRV_REQ
        klog("[SRV-REQ] post acceptOne fd", clientFd);
#endif
        if (clientFd < 0) continue;
#ifdef MKF_TRACE_SRV_REQ
        klog("[SRV-REQ] accept clientFd", clientFd);
#endif
        s_sync->spawnDetached(clientReaderThread, (void*)(long) clientFd);
    }
    return 0;
}

//Writer per-cliente — drena la OutputQueue de la Connection y hace
//transport->send(fd, ...). Detached: sale solo cuando conn->active pasa
//a false (via removeConnection). Es el ultimo dueno de Connection —
//hace delete de outputQueue + delete de la propia conn antes de terminar.
extern "C" void* clientWriterThread(void* arg) {
    Connection* conn = (Connection*) arg;
    IWindowTransport* t = windowServer->transport;
    static const int BATCH_CAP = 8192;
    while (conn->active) {
        OutMessage* msg = conn->outputQueue->popBlocking();
        if (!msg) continue;
        //Batch: acumula mensajes disponibles en cola y envia en un solo send.
        char batch[BATCH_CAP];
        int  pos = 0;
        while (msg) {
            if (pos + msg->len > BATCH_CAP) {
                if (pos > 0) { t->send(conn->fd, batch, pos); pos = 0; }
                t->send(conn->fd, msg->bytes, msg->len);
            } else {
                memcpy(batch + pos, msg->bytes, msg->len);
                pos += msg->len;
            }
            delete msg;
            msg = conn->outputQueue->pop();
        }
        if (pos > 0) t->send(conn->fd, batch, pos);
    }
    //Drenar restos + cleanup final.
    while (OutMessage* m = conn->outputQueue->pop()) delete m;
    delete conn->outputQueue;
    delete conn;
    return 0;
}

static void* clientReaderThread(void* arg) {
    int fd = (int)(long) arg;
    IWindowTransport* t = windowServer->transport;
#ifdef MKF_TRACE_SRV_REQ
    klog("[SRV-REQ] reader started fd", fd);
#endif
    while (true) {
        mkfree_msg rx;
        int n = t->recv(fd, &rx, sizeof(rx));
#ifdef MKF_TRACE_SRV_REQ
        klog("[SRV-REQ] recv n", n);
        if (n > 0) klog("[SRV-REQ] recv mtype", (int) rx.mtype);
#endif
        if (n <= 0) {
            //Disconnect cleanup — evento raro, no hot path.
            g_stateMutex->lock();
            windowServer->clientConnection->removeConnection(fd);
            g_stateMutex->unlock();
            t->close(fd);
            return 0;
        }
        //Determinar cuantos bytes extra tiene el comando (payload que viene
        //inmediatamente despues del mkfree_msg). Leerlos EN ESTE thread — el
        //dispatcher no debe tocar el fd, evita race sobre el socket.
        int extra = 0;
        switch ((int) rx.mtype) {
            case csCreateConnection:
                extra = (int) sizeof(HandshakeFlags);   //handshake extendido: flags
                break;
            case csCreateObject:
            case csCommandObject:
                extra = rx.parameter2;
                break;
            case csInvalidateRect:
                extra = (int) sizeof(Grect);
                break;
            case csInvalidateRects:
                extra = rx.parameter2 * (int) sizeof(Grect);
                break;
            default: break;
        }
        char* payload = 0;
        if (extra > 0) {
            payload = new char[extra];
            if (!WirePayloads::recvExact(t, fd, payload, extra)) {
                delete[] payload;
                g_stateMutex->lock();
                windowServer->clientConnection->removeConnection(fd);
                g_stateMutex->unlock();
                t->close(fd);
                return 0;
            }
        }
        //Hot path: push CommandEvent (con payload buffer) a la EventQueue.
        //El dispatcher (thread unico) toma g_stateMutex, ejecuta via
        //dispatch → executeCommnd. Respuestas van a la OutputQueue del cliente.
        windowServer->eventQueue->push(new CommandEvent(
            fd, (int) rx.mtype, rx.parameter1, rx.parameter2,
            payload, extra));
    }
    return 0;
}

void WindowServer::onActivate() {
    composer->changeResolution(800, 600);
    //El ctor de Desktop ya carga el wallpaper default. DesktopService se
    //instancia justo despues para mediar cambios en runtime.
    Desktop* destk = new Desktop(Grect(0, 0, 800, 600));
    windowManager->addFrame(destk);
    windowManager->setDesktop(destk);
    windowManager->activate((Frame*) destk);
    desktopService = new DesktopService(destk, composer);

    mainToolBar = new MainToolBar(Grect(0, 570, 800, 30));
    windowManager->addFrame(mainToolBar);
    eventBus->subscribe(mainToolBar);          //toolbar reacciona a WindowEvent
    protocol->setToolBar(mainToolBar);
    windowManager->activate((Frame*) mainToolBar);

    maximizedRect = Grect(0, 0, 800, 570);

    //Deco surface con ancho fijo (max) — evita el `new RenderSurface` en cada
    //commitPending y elimina el race del swap del _decoTable[wid] entre el
    //dispatch (resizeDecoSurface) y el render thread (composeWindow). Debe
    //ejecutarse ANTES del primer createDecoSurface (primer launch más abajo).
    composer->setMaxDecoWidth(maximizedRect.width());

    //Los apps hacen connect("/svc/windowserver") desde su ctor. Necesario que
    //setupListener() se haya llamado ANTES (main.cpp lo hace).
    char** arg = 0;
    // _launcher->launch("a/bin/debugviewer.elf", arg);

     
    // _launcher->launch("a/bin/fileExplorer.elf", arg);
   // _launcher->launch("a/bin/notepad.elf", arg);
    //_launcher->launch("a/bin/scrolltest.elf", arg);   //comentado — no lo lanzamos por ahora

    //terminal_w es el binario windowed dedicado - el modo lo determina el binario,
    //no un flag. Sin --windowed: la separacion de targets hace el flag innecesario.
    //char* termArgv[] = { (char*) "terminal_w", 0 };
    //_launcher->launch("a/bin/terminal_w.elf", termArgv);

    //terminal2 comentado — no lo lanzamos por ahora.
  //  char* term2Argv[] = { (char*) "term2", 0 };
  //  _launcher->launch("a/bin/term2.elf", term2Argv);

    //Debug viewer — muestra el ring de debug events (fase H).
   
    windowManager->setActiveMenu(0);

    //Main thread idle - el trabajo real esta en accept/reader threads +
    //input threads (mouse, keyboard, render).
    while (1) msleep(1000);
}

void WindowServer::dispatch(IEvent* ev) {
    //Lock del server ya tomado por EventDispatcher antes de llamar aqui.
    //MouseEvent llega crudo (dx/dy/dz/button) — dispatchMouse pide al composer
    //que mueva el cursor y genera los sub-eventos. KeyEvent llega crudo (sin
    //codepoint) — deliver() traduce con keyboardLayout. CommandEvent viene
    //del clientReaderThread — lo ejecutamos aqui. Las respuestas del server
    //salen por la OutputQueue del cliente (thread writer dedicado).
    if (ev->type() == evMouseMove) {
        dispatchMouse((MouseEvent*) ev);
        return;
    }
    if (ev->type() == evCommand) {
        CommandEvent* ce = (CommandEvent*) ev;
        executeCommnd(ce->fd, ce->mtype, ce->p1, ce->p2,
                      ce->payload, ce->payloadLen);
        return;
    }
    Frame* w = route(ev);
    if (w)
        deliver(w, ev);
}

Frame* WindowServer::route(IEvent* ev) {
    //MouseEvent no llega aca — dispatch() lo desvia a dispatchMouse.
    switch (ev->type()) {
        case evKeyDown:
        case evKeyUp:
            return windowManager->activeWindow();
        case evTimer: {
            TimerEvent* te = (TimerEvent*) ev;
            return windowManager->findById(te->targetWindow);
        }
        default:
            return 0;
    }
}

//F6-incremental: helper para postear un evento al EventObject del cliente.
//Agnostico del kind — se usa para click y mouse-move; se sumaran los demas
//kinds a medida que migren.
static inline void postEventToClient(ClientConnection* cc, int clientFd,
                                     int kind, int p1, int p2) {
    Connection* conn = cc->findByFd(clientFd);
    if (conn && conn->eventObj) conn->eventObj->post(kind, p1, p2);
}

void WindowServer::deliver(Frame* w, IEvent* ev) {
    //Los eventos de mouse los maneja dispatchMouse (llamado directo desde
    //dispatch). Aca solo llegan keyboard y timer.
    switch (ev->type()) {
        case evKeyDown:
        case evKeyUp: {
            KeyEvent* ke = (KeyEvent*) ev;
            if (w->frameType == ftWindow) {
                //Traduccion keycode+mods → codepoint aqui (el reader externo
                //pushea el KeyEvent sin codepoint; el layout vive en el core).
                //p1 = codepoint (char32_t completo).
                //p2 = (keycode << 16) | (modifiers & 0xFFFF).
                unsigned int codepoint = keyboardLayout->translate(ke->keycode, ke->modifiers);
                int kind = (ev->type() == evKeyDown) ? EVENT_KEY_DOWN : EVENT_KEY_UP;
                int p1   = (int) codepoint;
                int p2   = (int)((ke->keycode << 16) | (ke->modifiers & 0xFFFF));
                //F6-incremental: via EventObject
                postEventToClient(clientConnection, ((Window*) w)->clientFd,
                                  kind, p1, p2);
            }
            break;
        }
        case evTimer: {
            if (w->frameType == ftWindow) {
                TimerEvent* te = (TimerEvent*) ev;
                //F6-incremental: via EventObject
                postEventToClient(clientConnection, ((Window*) w)->clientFd,
                                  EVENT_TIMER, te->timerId, 0);
            }
            break;
        }
        default: break;
    }
}

//El composer mueve el cursor (via IInputContext, que el composer implementa).
//El server tracka el click state y despacha sub-eventos a la ventana correcta.
void WindowServer::dispatchMouse(MouseEvent* me) {
    IInputContext* ctx = composer->input();
    if (me->dx || me->dy) ctx->moveCursor(me->dx, me->dy);
    Gpoint pos = ctx->cursorPosition();

    //--- Click transitions contra el state persistente del server -----------
    if (_mouseClicked && me->button == 0) {
        //Up: delivera a la active window.
        Frame* active = windowManager->activeWindow();
        if (active && active->frameType == ftWindow) {
            Window* win = (Window*) active;
            int x = pos.x() - win->drawRect.x() - 1;
            int y = pos.y() - win->drawRect.y() - 24;
            win->onClickUp(pos);
            postEventToClient(clientConnection, win->clientFd, EVENT_CLICK_UP, x, y);
        }
        _mouseClicked = false;
    } else if (me->button != 0 && !_mouseClicked) {
        //Overlay routing PRIMERO — un overlay interactivo (launcher, tooltip
        //modal, etc.) atrapa el click antes que el flujo activo/hitTest.
        Overlay* ov = overlayManager->hitTest(pos);
        if (ov) {
            Gpoint local(pos.x() - ov->drawRect.x(), pos.y() - ov->drawRect.y());
            ov->onClickDown(local);
            _mouseClicked = true;
            return;
        }
        //Click afuera de cualquier overlay → cerrar overlays modales.
        overlayManager->dismissAllModal();

        //Down: hit-test + activate + deliver.
        Frame* active = windowManager->activeWindow();
        if (!active->drawRect.contains(pos) || active->frameType == ftDesktop) {
            if (active->frameType == ftMenu) windowManager->closeMenu();
            Frame* hit = windowManager->hitTest(pos);
            windowManager->activate(hit);
            active = hit;
        }
        if (active) {
            if (active->frameType == ftWindow) {
                Window* win = (Window*) active;
                int x = pos.x() - win->drawRect.x() - 1;
                int y = pos.y() - win->drawRect.y() - 24;
                win->onClickDown(me->button, pos);
                postEventToClient(clientConnection, win->clientFd, EVENT_CLICK_DOWN, x, y);
            } else if (active->frameType == ftToolBar) {
                ((MainToolBar*) active)->onClickDown(pos);
            } else if (active->frameType == ftMenu) {
                ((Menu*) active)->onClickDown(pos);
            }
        }
        _mouseClicked = true;
    }

    //--- Move — solo si hubo motion real ------------------------------------
    if (me->dx || me->dy) {
        Frame* active = windowManager->activeWindow();
        if (active && active->frameType == ftWindow) {
            Window* win = (Window*) active;
            if (win->onMoveActive) {
                win->changePosition(pos);
            } else if (win->drawRect.contains(pos)) {
                int x = pos.x() - win->drawRect.x() - 1;
                int y = pos.y() - win->drawRect.y() - 24;
                win->onMouseMove(pos);
                postEventToClient(clientConnection, win->clientFd, EVENT_MOUSE_MOVE, x, y);
            } else {
                Frame* noActive = windowManager->hitTestOnly(pos);
                if (noActive && noActive->frameType == ftWindow)
                    ((Window*) noActive)->onMouseMove(pos);
            }
        } else if (active && active->frameType == ftMenu) {
            if (active->drawRect.contains(pos))
                ((Menu*) active)->onMouseMove(pos);
        } else {
            Frame* noActive = windowManager->hitTestOnly(pos);
            if (noActive && noActive->frameType == ftWindow)
                ((Window*) noActive)->onMouseMove(pos);
        }

        //Hover routing al toolbar — independiente del active window. Un contains
        //barato por mouse move; sin impacto en el hot path de arrastre de ventanas.
        if (mainToolBar) {
            if (mainToolBar->drawRect.contains(pos))
                mainToolBar->onHoverMove(pos);
            else
                mainToolBar->onHoverLeave();
        }
    }

    //--- Wheel — solo si hubo scroll ----------------------------------------
    if (me->dz) {
        Frame* active = windowManager->activeWindow();
        if (active && active->frameType == ftWindow) {
            postEventToClient(clientConnection, ((Window*) active)->clientFd,
                              EVENT_MOUSE_WHEEL, me->dz, 0);
        }
    }
}

void WindowServer::apendMenu(Menu* menu) {
    windowManager->apendMenu(menu);
}

void WindowServer::resizeWindow(Window* window) {
    //F6-incremental: 1 send atomico (mkfree_msg + EventHeader + SurfaceGeometry)
    //via EventObject::postWithPayload. Cliente rellena SHM con fondo uniforme
    //y responde con csResizeCommit(seq).
    int* sharedPtr = (int*) window->painter->canvas->data();
    int newW = window->_pendingRect.width();
    int newH = window->_pendingRect.height();
    Gpadding ins = composer->decoration()->contentInsets();
    SurfaceGeometry geom = { newW - ins.left - ins.right,
                             newH - ins.top  - ins.bottom,
                             newW,
                             window->_pendingSeq };
    Connection* conn = clientConnection->findByFd(window->clientFd);
    if (conn && conn->eventObj) {
        conn->eventObj->postWithPayload(EVENT_RESIZE_REQUEST,
                                        window->wid, (int) sharedPtr,
                                        &geom, sizeof(geom));
    }
}

void WindowServer::notifyWindowClosed(Window* window) {
    postEventToClient(clientConnection, window->clientFd,
                      EVENT_WINDOW_CLOSED, window->wid, 0);
}

void WindowServer::sendSwapReady(Window* window) {
    Connection* conn = clientConnection->findByFd(window->clientFd);
    if (conn && conn->eventObj)
        conn->eventObj->post(EVENT_SWAP_READY, window->wid, 0);
}

void WindowServer::closeMenu() {
    windowManager->closeMenu();
}

//Primer arg es fd del cliente. El caller (reader thread) ya tiene el
//lock del server agarrado; los sends se encolan en las Connection.
void WindowServer::executeCommnd(int clientFd, int command, int parameter1, int parameter2,
                                  const char* payload, int payloadLen) {
    protocol->execute(clientFd, command, parameter1, parameter2, payload, payloadLen);
}

WindowServer::~WindowServer() {
    //Solo destruimos lo que este ctor creo. Todo el resto (bus/WM/composer/
    //queue/timers/clients/clip/dbus/service) vive en el WindowSubsystem
    //(destruido por main); transport/protocol tambien viven en main.
    //El eventServer (reader de input) vive en la composition root — main.cpp lo owna.
    if (desktopService) delete desktopService;
    delete eventDispatcher;
}
