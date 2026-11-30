#ifndef WINDOWSERVER_H
#define WINDOWSERVER_H
#include "../Composer/Composer.h"
#include "ClientConnection.h"
#include "events/Event.h"
#include "events/EventQueue.h"
#include <basics/grect.h>
#include "interface/IMutex.h"

class EventDispatcher;
class ISynchronization;
class IApplicationLauncher;
class TimerServer;
class WindowManager;
class OverlayManager;
class WindowEventBus;
class IWindowProtocol;
class WindowService;
class DesktopService;
class MainToolBar;
class Menu;
class Frame;
class IWindowTransport;
class WindowSubsystem;
class KeyboardLayout;

//Mutex global que protege TODO el estado mutable del server (windows list,
//composer state, activeWindow, etc.). Definido en windowserver.cpp; expuesto
//aqui para que el render thread (main.cpp) tambien lo tome al llamar present().
extern IMutex* g_stateMutex;


enum eCommandServer {
    csCreateConnection,  //handshake inicial (reply simple, p1=eventHandle).
    csInvalidateRect,    //cliente notifica que una zona cambio; server acumula damage
    csInvalidateRects,   //batch damage rects. p1=wid, p2=count.

    //csWake→esEvent(EVENT_WAKE): rebote server→cliente para despertar recv()
    //bloqueado (uso: timers locales en pthread → invalidate → wake).
    csWake,

    //===== Fase 2: wire generico de lifecycle de objetos ==================
    csCreateObject,      //client->server: p1=eObjectType, p2=payloadSize
    csDestroyObject,     //client->server: p1=handle. Fire-and-forget.
    esObjectCreated,     //server->client reply: p1=handle, p2=extraDataSize

    //===== Fase 3: ioctl-style para configuracion de objetos ==============
    csCommandObject,     //client->server: p1=handle, p2=payloadSize.
                         //  payload: WindowCommandHeader { opcode } + data.

    //===== F6: canal unificado server→cliente =============================
    //Todos los eventos server→cliente (clicks, keys, mouse move, wheel,
    //resize, clipboard, wake, debug bus notifications) viajan por aqui
    //envueltos en un EventHeader. Ver eEventKind + EventHeader en mkfreewire.h.
    esEvent              //server→cliente: p1=eventHandle, p2=payloadSize.
                         //  payload: EventHeader { kind, p1, p2 } + optional extras.
};

//Coordinador delgado. Cede la lista de frames + foco al WindowManager y el
//dispatch del wire protocol al WindowProtocol. Se queda con el listener socket,
//el routing/delivery de IEvent, y el wire-up de subsistemas.
class WindowServer {
public:
    //Recibe todas las dependencias por DI — el server NO decide impl concreta
    //ni las owna. El composition root (main.cpp) las construye. `subsystem`
    //trae WM/composer/service/etc. ya construidos y cableados. `protocol`
    //entra por ctor gracias a que main puede crearlo con subsystem->service().
    WindowServer(IWindowTransport*    transport,
                  KeyboardLayout*      keyboardLayout,
                  WindowSubsystem*     subsystem,
                  IWindowProtocol*     protocol,
                  ISynchronization*    sync,
                  IApplicationLauncher* launcher);
    ~WindowServer();
    void onActivate();
    void setupListener();
    //dispatch/deliver/resizeWindow/executeCommnd corren bajo el lock del
    //server. Los sends al cliente van directos al transport (send() AF_LOCAL
    //en mkfreeOS es no-bloqueante — write en ring de 4 KB del peer y retorna).
    void dispatch(IEvent* ev);
    void apendMenu(Menu* menu);
    void closeMenu();
    //Notificacion outbound al cliente cuando la ventana cambia de tamano.
    //El send unificado (EVENT_RESIZE_REQUEST + geom via EventObject) va al transport.
    void resizeWindow(Window* window);
    //Notificacion outbound al cliente cuando el usuario cierra la ventana (X).
    //El cliente llama exit() al recibirlo; el cleanup real (closeFrame + shmdt
    // + delete) lo hace WindowService::destroyWindow() al detectar la desconexion.
    void notifyWindowClosed(Window* window);
    //Notificacion outbound tras commitPending: el servidor aplico la nueva
    //geometria y el back slot esta libre. El cliente puede copiar _local al
    //back slot y enviar WINDOW_SWAP_BUFFER para promoverlo a front.
    void sendSwapReady(Window* window);
    //Primer arg es el fd del cliente sobre el que se recibio el mensaje.
    //Delega en WindowProtocol. `payload` es el buffer con extra data del
    //wire (ya leido por el reader thread antes de pushear el CommandEvent).
    void executeCommnd(int clientFd, int command, int parameter1, int parameter2,
                       const char* payload, int payloadLen);

    //Transport abstracto (Fase transporte). NOT owned — vive en main.
    //Todo I/O de mensajes (setup listener, accept, send/recv per-cliente,
    //close) pasa por este puntero — el server no toca socket() directo.
    IWindowTransport*  transport;
    //Aliases al WindowSubsystem — NOT owned, el subsystem los borra.
    //Cableados en el ctor para que threads externos y onActivate sigan
    //accediendo por windowServer->xxx() sin conocer el subsystem.
    Composer*         composer;
    ClientConnection* clientConnection;
    WindowManager*     windowManager;
    OverlayManager*    overlayManager;
    WindowEventBus*    eventBus;
    WindowService*     service;
    EventQueue*        eventQueue;
    TimerServer*       timerServer;
    //Creados por el server (dependen de `this`).
    DesktopService*    desktopService;   //creado en onActivate tras el Desktop
    EventDispatcher*   eventDispatcher;  //owned — consumidor unico de eventQueue
    //Otras deps de plataforma NOT owned.
    IWindowProtocol*   protocol;
    //Layout de teclado — NOT owned; el composition root lo construye y lo
    //inyecta. Usado dentro de dispatch() para traducir keycode → codepoint
    //antes de mandarle el evento al cliente. El reader externo no lo toca.
    KeyboardLayout*    keyboardLayout;
    //Fabrica de primitivas de sincronización — NOT owned. Expuesta para que
    //UI subsystems (p.ej. MainToolBar dwell timers) puedan hacer spawnDetached
    //sin duplicar la referencia estática del windowserver.cpp.
    ISynchronization*  sync;
    Grect              maximizedRect;

    //Getter público del launcher — usado por overlays interactivos
    //(AppLauncherOverlay) para spawnear apps sin exponer todo el server.
    IApplicationLauncher* launcher() const { return _launcher; }
    MainToolBar* toolBar() const { return mainToolBar; }

private:
    Frame* route(IEvent* ev);
    void    deliver(Frame* w, IEvent* ev);
    //Handling del paquete crudo de mouse: pide al composer que mueva el cursor,
    //detecta transiciones de click contra `_mouseClicked` y despacha sub-eventos.
    void    dispatchMouse(class MouseEvent* me);
    MainToolBar*          mainToolBar;
    IApplicationLauncher* _launcher;    //not owned
    //Estado del boton izquierdo (para detectar transicion down→up entre paquetes).
    bool                  _mouseClicked;
};

#endif
