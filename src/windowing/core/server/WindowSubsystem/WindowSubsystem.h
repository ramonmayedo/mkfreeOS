#ifndef WINDOWSUBSYSTEM_H
#define WINDOWSUBSYSTEM_H

class IWindowTransport;
class IVideoOutput;
class IDecorationTheme;
class ICursorTheme;
class ISharedMemoryService;
class ISynchronization;
class WindowEventBus;
class WindowManager;
class OverlayManager;
class Composer;
class EventQueue;
class TimerServer;
class ClientConnection;
class ClipboardService;
class DebugEventBus;
class WindowService;

//Bundle de subsistemas internos del windowserver. Construye toda la cascada
//(bus → WM → composer → queue → timers → clients → clip → dbus → service)
//en el ctor y la expone via getters.
//
//Aisla el composition root (main) de los detalles internos: main solo
//conoce esta clase — no WM/composer/bus/queue/timerServer/sclientConnection.
//Permite construir el WindowService antes que el server, para que el
//protocol pueda inyectarse por ctor sin two-step (`setProtocol`).
//
//Owna TODO lo que construye. Dtor borra en orden que respeta cross-refs.
class WindowSubsystem {
public:
    //Recibe SOLO las dependencias de plataforma que el bundle propaga a
    //sus internos (transport → clip/dbus; video + temas → composer).
    WindowSubsystem(IWindowTransport*     transport,
                    IVideoOutput*         videoOutput,
                    IDecorationTheme*     decoTheme,
                    ICursorTheme*         cursorTheme,
                    ISharedMemoryService* shmSvc,
                    ISynchronization*     sync,
                    int                   serverPid);
    ~WindowSubsystem();

    //Getters — usados por el server (para cablear sus punteros a estos
    //internos) y por main (para construir el protocol con el service).
    WindowService*     service() const;
    WindowManager*     windowManager() const;
    OverlayManager*    overlayManager() const;
    Composer*         composer() const;
    WindowEventBus*    eventBus() const;
    EventQueue*        eventQueue() const;
    TimerServer*       timerServer() const;
    ClientConnection* clientConnection() const;

private:
    WindowEventBus*    _bus;
    WindowManager*     _wm;
    OverlayManager*    _overlayMgr;
    Composer*         _composer;
    EventQueue*        _queue;
    TimerServer*       _timers;
    ClientConnection* _clients;
    ClipboardService*  _clip;
    DebugEventBus*     _dbus;
    WindowService*     _service;
};

#endif
