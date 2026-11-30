#include "gwindowwidget.h"
#include <CClient/CClient.h>
#include <ClientObjects/WindowSurface.h>
#include <interface/IClientRuntime.h>     //setWakeCallback / drainTasks
#include "../basics/surface.h"       //SurfaceGeometry
#include "../basics/bufferedsurface.h"        //decorador para double buffer opt-in
#include "../core/theme.h"                    //root.theme() para pre-fill de resize
#include <mkfreewire.h>              //EVENT_RESIZE_REQUEST (F6-incremental)

GWindowWidget::GWindowWidget(int x, int y, int w, int h)
    : _window(x, y, w, h),
      _host(&_window),
      _root(&_host),
      _client(0),
      _surfaceMutex(PTHREAD_MUTEX_INITIALIZER) {}

GWindowWidget::~GWindowWidget() {
    pthread_mutex_destroy(&_surfaceMutex);
}

void GWindowWidget::setTitle(const char* t) {
    _window.setCaption(t);
}

void GWindowWidget::setIconPath(const char* p) {
    _window.setIconPath(p);
}

void GWindowWidget::setLayout(ILayoutManager* l) { _root.setLayout(l); }
void GWindowWidget::addChild   (IWidget* w)      { _root.addChild(w); }
void GWindowWidget::removeChild(IWidget* w)      { _root.removeChild(w); }

void GWindowWidget::attach(CClient* client) {
    _client = client;
    _window.attach(client);
    //Si el opt-in de double buffer está activo, envuelve la WindowSurface
    //inicial (creada por CClient::createWindow) en un BufferedSurface —
    //widgets pintan en el local; present() bulk-copy al SHM.
    //
    //takeSurface() (no getSurface): transfiere ownership fuera de _window
    //y deja _surface=0. Sin esto, setSurface(new BufferedSurface(raw))
    //hace delete del raw antes de que BufferedSurface lo consuma → vtable
    //dangling → salto a EIP=0 al primer virtual call (#PF-KILL histórico).
    if (_doubleBuffer) {
        ISurface* raw = _window.takeSurface();
        if (raw) _window.setSurface(new BufferedSurface(raw));
    }
    //Registrar el wake — cualquier runtime->post() desde un worker despierta
    //el main que este en recvServerMsg. Necesita wid (asignado por attach).
    IClientRuntime* rt = client->runtime();
    if (rt) rt->setWakeCallback(&GWindowWidget::wakeThunk, this);
}

//Static: recibe ctx = this (GWindowWidget*). Trampolin para poder pasar la
//funcion como plain ptr al runtime.
void GWindowWidget::wakeThunk(void* ctx) {
    GWindowWidget* self = (GWindowWidget*) ctx;
    if (!self || !self->_client) return;
    self->_client->wake(self->_window.wid);
}

void GWindowWidget::show() {
    _window.show();
    //Frame inicial — full-frame para pintar el fondo sobre la memoria
    //recien mapeada. repaint() = markAllDirty + repaintDirty internamente.
    _root.repaint();
}

void GWindowWidget::run() {
    if (!_client) return;
    int cmd, p1, p2;
    while (_client->recvServerMsg(&cmd, &p1, &p2)) {
        //Inner drain loop: procesar TODOS los eventos pendientes antes de
        //pintar. Coalesce burst tipicos (mouse-move drag = decenas por
        //segundo, key repeat, salvos de EVENT_WAKE por timers) en 1 solo
        //repaint con el damage acumulado.
        do {
            if (cmd == EVENT_WINDOW_CLOSED) {
                //Server cierra la ventana (X del usuario): salir del loop.
                //El proceso termina limpiamente; el server detecta la desconexion
                //y hace el cleanup real (closeFrame + shmdt + delete) desde ahi.
                return;
            } else if (cmd == EVENT_SWAP_READY) {
                //Protocolo SWAP: el server aplico el resize y libero el back slot.
                //swapReady() copia _local al back slot y envia WINDOW_SWAP_BUFFER.
                ISurface* s = windowSurface();
                if (s) s->swapReady();
            } else if (cmd == EVENT_RESIZE_REQUEST) {
                //Handshake fuera del dispatch de widgets — swap del surface
                //y ack al server. p1 = wid, p2 = sharedPtr al nuevo bitmap.
                //handleResize marca todo dirty via _root.markAllDirty.
                handleResize(p1, p2);
            } else if (cmd == EVENT_CLIPBOARD_LOST) {
                //Otro cliente reclamo el clipboard — limpiar cache local.
                _client->clipboardLost();
            } else if (_customHandler &&
                       _customHandler(_customHandlerUserData, cmd, p1, p2)) {
                //Handler custom consumio el evento (ej. DebugViewer intercepta
                //EVENT_DEBUG_BUFFER_*/TICK). No dispatch a widgets.
            } else {
                _root.dispatchInput(cmd, p1, p2);
            }
        } while (_client->hasPendingMsg()
                 && _client->recvServerMsg(&cmd, &p1, &p2));

        //UI-thread protocol (Fase 1): drenar tareas posteadas por workers
        //ANTES del repaint. Asi el paint ve el estado post-mutacion
        //(scrollbar sync, terminal.print, etc.). Con cola vacia es no-op.
        IClientRuntime* rt = _client->runtime();
        if (rt) rt->drainTasks();

        //Damage-driven: solo pintar si algun widget se marco dirty via
        //invalidate() durante el dispatch (o si handleResize marco todo).
        //Eventos "puros" como EVENT_WAKE o hover sin cambio visual saltan
        //repaint completo — ahorro tipico >90% de frames en apps ociosas.
        if (_root.hasDirty()) _root.repaintDirty();

        //Enviar csResizeCommit encolado por handleResize DESPUÉS del
        //repaint — el buffer ya contiene los widgets pintados cuando
        //el server aplica el commit. Evita el pantallazo blanco que
        //ocurría cuando el server rendereaba entre el pre-fill (solo
        //bg) y el repaintDirty.
        if (_pendingResizeSeq > 0) {
            _client->sendResizeCommit(_pendingResizeWid, _pendingResizeSeq);
            _pendingResizeSeq = 0;
            _pendingResizeWid = 0;
        }
    }
}

void GWindowWidget::handleResize(int wid, int sharedPtr) {
    //Wrapper legacy — lee geom del socket y delega.
    SurfaceGeometry geom;
    if (!_client->recvSurfaceGeometry(&geom)) return;
    handleResizeWithGeom(wid, sharedPtr, geom);
}

void GWindowWidget::handleResizeWithGeom(int wid, int sharedPtr,
                                         const SurfaceGeometry& geom) {
    int* shmPixels = (int*) sharedPtr;

    //Pre-fill del SHM sólo tiene sentido en modo shared (widgets pintan
    //directo en el SHM y hay ventana entre swap y repaint). En modo
    //double buffer el _local del BufferedSurface absorbe el pintado
    //incremental — no pre-fill del SHM.
    if (!_doubleBuffer) {
        int bg = _root.theme().windowBackground.valColor() | 0xFF000000;
        for (int y = 0; y < geom.height; y++) {
            int* row = shmPixels + y * geom.stride;
            for (int x = 0; x < geom.width; x++) row[x] = bg;
        }
    }

    //Crea el WindowSurface con acceso al doble slot del SHM. Si double buffer
    //esta activo, envuelve en BufferedSurface y arma el swap para que present()
    //quede suprimido hasta recibir EVENT_SWAP_READY del server.
    ISurface* fresh = new WindowSurface(_client, wid, shmPixels,
                                        geom.width, geom.height, geom.stride,
                                        _client->shmBase(), _client->shmSlotBytes());
    if (_doubleBuffer) {
        fresh = new BufferedSurface(fresh);
        fresh->armSwap();   //suprime present() hasta EVENT_SWAP_READY
    }
    //Bajo lock: si un timer thread está usando el surface anterior
    //(GTerminal::flush blit-eando), tiene que terminar antes de que
    //setSurface borre ese puntero. Sin esto → #PF-KILL intermitente
    //durante resize (R1).
    pthread_mutex_lock(&_surfaceMutex);
    _window.setSurface(fresh);
    pthread_mutex_unlock(&_surfaceMutex);

    //Marca todo dirty — el proximo repaintDirty (al final del run() loop)
    //sincroniza bounds y pinta el frame completo con el nuevo tamano.
    _root.markAllDirty();

    //Defer del sendResizeCommit hasta POST-repaint. El commit lo
    //enviamos tras _root.repaintDirty() en el run() loop — el buffer
    //ya contiene los widgets pintados cuando el server aplica el commit.
    _pendingResizeWid = wid;
    _pendingResizeSeq = geom.seq;
}
