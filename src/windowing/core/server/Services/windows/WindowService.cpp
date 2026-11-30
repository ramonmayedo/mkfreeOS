#include "WindowService.h"
#include "../WindowServer.h"
#include "../interface/ISharedMemoryService.h"

extern WindowServer* windowServer;
#include "../../WindowManager/WindowManager.h"
#include "../../Composer/Composer.h"
#include "../../Composer/DecorationRenderer.h"
#include "../events/TimerServer.h"
#include "../ClientConnection.h"
#include "../desktop/MainToolBar.h"
#include "../clipboard/ClipboardService.h"
#include "../debug/DebugEventBus.h"
#include "Window.h"
#include <stdio.h>

WindowService::WindowService(WindowManager*        wm,
                             Composer*            composer,
                             TimerServer*         ts,
                             ClientConnection*    cc,
                             ClipboardService*    clipboard,
                             DebugEventBus*       debugBus,
                             ISharedMemoryService* shmSvc) {
    _wm               = wm;
    _composer         = composer;
    _timerServer      = ts;
    _clientConnection = cc;
    _toolBar          = 0;
    //Clipboard + DebugBus llegan ya construidos con el transport que el
    //server les inyecto. El WindowService NO conoce el transport — es
    //fachada de aplicacion pura. Los owna via dtor.
    _clipboard        = clipboard;
    _debugBus         = debugBus;
    _shmService       = shmSvc;   //not owned — inyectado desde composition root
}

WindowService::~WindowService() {
    while (_pendingCommits.count()) {
        PendingCommit* pc = _pendingCommits.removeFirst();
        delete pc;
    }
    delete _clipboard;
    delete _debugBus;
}

void WindowService::setToolBar(MainToolBar* tb) { _toolBar = tb; }

void WindowService::createConnection(int clientFd) {
    _clientConnection->addConnection(clientFd);
}

CreateWindowResult WindowService::createWindow(int clientFd, Grect& rect,
                                              int keyShared, int shmBytes) {
    //klog("[SVC] createWindow clientFd=", clientFd);
    //Convencion (estilo toolkit real): el `rect` que envia el cliente es su
    //CLIENT AREA — donde quiere pintar. El server anade la decoracion
    //(titlebar + eventuales bordes laterales/inferiores en otros temas)
    //ampliando la ventana en pantalla. Los offsets salen del tema — NO
    //hardcode a `titleHeight`. Un tema con bordes laterales llena `left`/
    //`right` y este calculo lo respeta sin tocar el server.
    (void) shmBytes;   //el cliente ya valido el tamaño; server solo hace attach
    Gpadding ins = _composer->decoration()->contentInsets();
    Grect screenRect(rect.x(), rect.y(),
                     rect.width()  + ins.left + ins.right,
                     rect.height() + ins.top  + ins.bottom);
    //El cliente creo el SHM (screenWidth*screenHeight*4); server hace attach.
    ISharedMemory* shm = _shmService->attach(keyShared);
    if (!shm) { CreateWindowResult fail = {-1,0,0,0,0,0}; return fail; }
    Window* window = new Window(screenRect, shm);
    window->clientFd = clientFd;
    //Inyecta las shapes del tema — normal (rounded) y fallback (rect para
    //maximizadas). El composer las consulta en composeRegion via
    //Window::activeShape().
    window->setShapes(_composer->decoration()->windowShape(),
                      _composer->decoration()->rectShape());
    _wm->createWindow(window);
    //Crea la RenderSurface de deco para esta ventana (ownership en WindowComposer).
    //Se hace aqui, tras createWindow (que asigna window->wid), y antes de showWindow.
    int titleH = _composer->decoration()->titleHeight();
    _composer->createDecoSurface(window->wid, screenRect.width(), titleH);
    //painter ES el buffer de contenido — server no lo toca.
    //Wire: sharedPtr = start del painter. Reportamos al cliente sus dims
    //cliente originales (no la ventana total): usableHeight = rect.height().
    CreateWindowResult out;
    out.wid          = window->wid;
    out.sharedPtr    = (int*)window->painter->canvas->data();
    out.keyShared    = window->keyShared;
    out.usableWidth  = rect.width();
    out.usableHeight = rect.height();
    out.stride       = screenRect.width();
    return out;
}

void WindowService::showWindow(int wid) {
    //klog("[SVC] showWindow wid=", wid);
    Window* wind = _wm->findById(wid);
    if (wind == 0) { printf("[SVC]   FAIL findById=null wid=%d\n", wid); return; }
    //addApp registra la ventana en la toolbar; el icono lo obtenemos del cache
    //del DecorationRenderer (dedup por path). activate() maneja damage/reorden.
    GgraphicsBitmap* ico = _composer->decoration()->getIcon(wind->iconPath.c_str());
    if (_toolBar && ico) _toolBar->addApp(wind->id(), ico);  //ico null si iconPath vacio
    //Deco pinta on-demand en el proximo compose.
    wind->markDecoDirty();
    _wm->activate((Frame*) wind);
}

void WindowService::resizeWindow(int wid) {
    Window* wind = _wm->findById(wid);
    if (!wind) return;
    wind->markDecoDirty();
    _composer->drawWindow(wind);
}

void WindowService::setCaption(int wid, const char* caption) {
    Window* wind = _wm->findById(wid);
    if (!wind) return;
    wind->setCaption(caption);
}

void WindowService::setIconPath(int wid, const char* path) {
    Window* wind = _wm->findById(wid);
    if (!wind) return;
    wind->setIcon(path);
}

void WindowService::invalidateRect(int wid, Grect& /*rect*/) {
    //drawRectDirty tiene desfase de coords: el cliente escribe desde (0,0)
    //del canvas pero drawRectDirty busca desde (1,24) -> lee datos vacios.
    //Se repinta la ventana completa - mismo path que al moverla.
    //Optimizar con dirty rect correcto cuando se corrija el puntero del cliente.
    Window* window = _wm->findById(wid);
    if (!window) return;
    _composer->drawWindow(window);
}

void WindowService::invalidateRects(int wid, const Grect* rects, int count) {
    if (!rects || count <= 0) return;
    Window* window = _wm->findById(wid);
    if (!window) return;
    //TODO Fase H.2: auto-emit dchDamage con proteccion contra loop
    //(el viewer se repinta al recibir eventos → invalidateRects → emit →
    //viewer → ... loop infinito). Requiere filtrar wids que son
    //subscribers, o rate-limit. Deferido — el MVP solo forwardea
    //Debug::log emissions de apps.
    //Los rects del cliente vienen en coords del CONTENT AREA (0,0 = top-left
    //del area util, ya sin decoracion). drawRectDirty asume coords del outer
    //frame (que incluye el titulo). Trasladar por contentInsets antes de
    //pushear damage — corrige el offset del titulo (bug de la Fase E: los
    //rects caian dentro del title bar en pantalla y el content no se recomponia
    //hasta que un mouse-move posterior forzaba damage cubriendo el content).
    //Menu/toolbar (otros callers de drawRectDirty) no tienen decoracion, por
    //eso el offset se aplica aca — no en el composer.
    Gpadding ins = _composer->decoration()->contentInsets();
    for (int i = 0; i < count; i++) {
        Grect r = rects[i];
        r.move(ins.left, ins.top);
        _composer->drawRectDirty(window, r);
    }
}

int WindowService::createTimer(int wid, int intervalMs, bool periodic) {
    Window* win = _wm->findById(wid);
    if (!win) return -1;
    return _timerServer->createTimer(win->id(), intervalMs, periodic);
}

void WindowService::destroyTimer(int timerId) {
    _timerServer->destroyTimer(timerId);
}

void WindowService::commitClientResize(int wid, int seq) {
    //Defer al próximo tick del compositor. Ejecutar commitPending aquí
    //(bajo g_stateMutex del EventDispatcher) mutaba dims/buffer mientras
    //el render corría fuera del lock — race → pixels basura durante
    //resize. Encolar es O(1); onBeforeBuildFrame drena antes del snapshot,
    //cuando el render anterior ya terminó y el próximo aún no ha empezado.
    PendingCommit* pc = new PendingCommit;
    pc->wid = wid;
    pc->seq = seq;
    _pendingCommits.add(pc);
}

//IFrameHook: llamado por Composer::buildFrame antes del snapshot, bajo
//g_stateMutex. Único momento seguro para mutar dims/buffer sin race
//con render.
void WindowService::onBeforeBuildFrame() {
    while (_pendingCommits.count()) {
        PendingCommit* pc = _pendingCommits.removeFirst();
        Window* w = _wm->findById(pc->wid);
        if (w) w->commitPending(pc->seq);   //guard descarta si ya cerrada
        delete pc;
    }
}

void WindowService::setOpacity(int wid, int opacity) {
    Window* w = _wm->findById(wid);
    if (w) w->setOpacity(opacity);
}

void WindowService::destroyWindow(Window* w) {
    if (!w) return;
    //Limpia pending resize antes de destruir (cancelResize usa el puntero w).
    _composer->cancelResize(w);
    //IPC_RMID marca el segmento para borrado en el kernel.
    if (w->keyShared > 0)
        _shmService->destroy(w->keyShared);
    //No-op si Window::close() ya la saco del WM (boton X). Elimina del
    //z-order/registry si todavia esta registrada (proceso muerto sin X).
    _wm->close(w->wid);
    _composer->releaseWindowDecoRef(w->wid);
    //Frame::~Frame ejecuta shmdt (libera el attachment del servidor).
    delete w;
}

