#ifndef GWINDOWWIDGET_H
#define GWINDOWWIDGET_H
#include <ClientObjects/CWindow.h>
#include "../basics/isurface.h"
#include "../basics/surface.h"    //SurfaceGeometry
#include "cwindowhost.h"
#include "widgetroot.h"
#include <pthread.h>

class CClient;
class ILayoutManager;
class IWidget;
class Theme;

//Facade app-facing que empaqueta el bootstrap del toolkit: CWindow +
//CWindowHost + WidgetRoot en una sola clase con API limpia. Las apps
//normalmente solo tocan GWindowWidget; el resto (host, root) queda
//encapsulado.
//
//Uso tipico:
//    CClient client;
//    GWindowWidget win(50, 50, 400, 400);
//    win.setTitle("MyApp");
//    win.setLayout(new VBoxLayout);   //cuando existan concretos
//    win.addChild(new MiPanel);
//    win.attach(&client);
//    win.show();
//    win.run();
class GWindowWidget {
public:
    GWindowWidget(int x, int y, int width, int height);
    ~GWindowWidget();

    //Propiedades — se aplican al CWindow interno. Setters idempotentes:
    //antes de attach solo se guardan; despues envian al server.
    void setTitle   (const char* t);
    void setIconPath(const char* p);

    //Contenido del arbol — delega al WidgetRoot interno.
    void setLayout  (ILayoutManager* l);
    void addChild   (IWidget* w);
    void removeChild(IWidget* w);

    //Tema — puntero externo (owned por el app). Pasar nullptr = usar
    //el defaultTheme built-in. Tipico: la app tiene UN Theme y llama
    //setTheme en cada ventana para consistencia.
    void         setTheme(const Theme* t) { _root.setTheme(t); }
    const Theme& theme() const            { return _root.theme(); }

    //Habilita double buffer client-side: envuelve la WindowSurface en
    //un BufferedSurface con heap local. Widgets pintan en el local;
    //present() bulk-copy al SHM. Elimina el pintado incremental
    //visible al server → sin parpadeo durante resize/repaint. Duplica
    //la memoria por ventana (width×height×4). Default false — llamar
    //ANTES de attach() para que aplique al surface inicial.
    void setDoubleBuffer(bool enabled) { _doubleBuffer = enabled; }
    bool doubleBuffer() const          { return _doubleBuffer; }

    //Lifecycle.
    void attach(CClient* client);
    void show();
    //Bloquea drenando eventos del server. Retorna cuando recvServerMsg
    //devuelve false (server cerro la conexion / ventana destruida).
    //Cada evento dispara dispatchInput + repaint (MVP; damage-driven llega
    //cuando haya widgets que se auto-invaliden).
    void run();

    //Escape hatch: acceso al root para casos avanzados (foco imperativo,
    //hitTest desde app, invalidate manual). Uso normal: no hace falta.
    WidgetRoot* root() { return &_root; }
    //Escape hatch: acceso al CClient para casos avanzados (subscribe a
    //bus de debug, envios ad-hoc). Solo valido tras attach.
    CClient*    client() { return _client; }

    //Escape hatch: surface del window (framebuffer compartido con el server).
    //Uso: widgets como GTerminal cuyo motor pinta a ritmo propio (timer)
    //necesitan presentar sin esperar al proximo event que dispare repaint.
    //THREAD-SAFETY: cualquier acceso al surface desde un thread que NO sea
    //el event loop (ej. timer thread del terminal) debe envolverse en
    //lockSurface()/unlockSurface(). handleResize toma el mismo lock antes
    //de borrar el surface previo — sin esto hay #PF-KILL por dangling ptr
    //cuando el timer usa un surface que main acaba de liberar (R1).
    ISurface* windowSurface() const { return _window.getSurface(); }
    void      lockSurface()         { pthread_mutex_lock(&_surfaceMutex); }
    void      unlockSurface()       { pthread_mutex_unlock(&_surfaceMutex); }

    //Handler para cmds del wire que el loop default no conoce (kinds custom
    //como EVENT_DEBUG_BUFFER_*/TICK). Retorna true si consumio el evento
    //(no dispatch a widgets); false = fall-through al default. Uso: DebugViewer
    //intercepta EVENT_DEBUG_BUFFER_ADD/REMOVE/TICK, monta el SHM ring del
    //producer y drena slots. userData es passthrough para el handler.
    typedef bool (*CustomMessageHandler)(void* userData, int cmd, int p1, int p2);
    void setMessageHandler(CustomMessageHandler h, void* userData) {
        _customHandler = h;
        _customHandlerUserData = userData;
    }

private:
    //Handshake EVENT_RESIZE_REQUEST → csResizeCommit + swap del ISurface.
    //Encapsula el resize entero — apps no ven nada.
    //Dos formas:
    //  handleResize(wid, sharedPtr): hace recvSurfaceGeometry y delega. Uso
    //    directo desde el handler del evento cuando NO coalesce.
    //  handleResizeWithGeom(wid, sharedPtr, geom): trabaja con geom ya
    //    leído. Uso desde el coalescing (drenamos geom en el burst y
    //    aplicamos sólo el último).
    void handleResize(int wid, int sharedPtr);
    void handleResizeWithGeom(int wid, int sharedPtr, const SurfaceGeometry& geom);

    //Wake callback registrado en el runtime en attach(). Cualquier post()
    //desde un worker dispara esto — envia csWake al server, que rebota
    //EVENT_WAKE y saca al main del recvServerMsg. Estatico para poder
    //pasarlo como plain function ptr; ctx = this.
    static void wakeThunk(void* ctx);

    //ORDEN DE DECLARACION IMPORTA: es tambien el orden de inicializacion.
    //_window primero porque _host lo referencia; _host antes que _root
    //porque _root lo referencia. Cambiar el orden rompe la init chain.
    CWindow      _window;
    CWindowHost  _host;
    WidgetRoot   _root;
    CClient*     _client;
    //Custom message handler (Fase H): null = usar el default (dispatchInput).
    CustomMessageHandler _customHandler = 0;
    void*                _customHandlerUserData = 0;

    //Defer del csResizeCommit: enviamos DESPUÉS de repaintDirty para
    //que el server aplique el commit cuando el buffer ya tiene el
    //content pintado. Sin esto, ventana entre pre-fill (solo bg) y
    //repaint → server renderiza pantallazo blanco. seq==0 → sin pending.
    int _pendingResizeSeq = 0;
    int _pendingResizeWid = 0;

    //Opt-in del double buffer client-side. Default false — solo apps
    //que necesitan resize sin parpadeo lo activan (paga memoria extra
    //= width×height×4 por ventana).
    bool _doubleBuffer = false;

    //Serializa acceso al surface entre el main event loop (handleResize
    //swappea) y threads externos (timer del terminal blit-ea directo al
    //surface). Sentinel LAZY — primer lock inicializa en kernel. Init
    //en el ctor (init list) — la sintaxis default-member-init con
    //aggregate-init de macro no es portable a este C++.
    mutable pthread_mutex_t _surfaceMutex;
};

#endif
