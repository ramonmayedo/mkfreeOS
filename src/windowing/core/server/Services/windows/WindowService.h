#ifndef WINDOWSERVICE_H
#define WINDOWSERVICE_H
#include <basics/grect.h>
#include <basics/list.h>                          //Clist para _pendingCommits
#include "../../Composer/IFrameHook.h"

class Window;
class WindowManager;
class Composer;
class TimerServer;
class ClientConnection;
class MainToolBar;
class ClipboardService;
class DebugEventBus;
class ISharedMemoryService;

//Payload devuelto por createWindow — el Protocol lo empaqueta al formato
//wire. El Protocol lo convierte a WindowCreatedPayload y lo envia como
//parte de esObjectCreated (F2). Asi el cliente recibe todo (ptr + shmKey +
//geometria) en un unico reply, sin saber de la decoracion.
struct CreateWindowResult {
    int  wid;
    int* sharedPtr;
    int  keyShared;
    int  usableWidth;    //ancho util del slice compartido
    int  usableHeight;   //alto util del slice compartido
    int  stride;         //ints por fila en el bitmap subyacente
};

//Capa de aplicacion. Coordina los subsistemas del server (WM, composer,
//timers, connection pool, toolbar) y expone una operacion por metodo.
//NO toca sockets — fachada pura de aplicacion. Los subsistemas que si
//envian al cliente (clipboard, debug bus) llegan ya construidos con su
//transport; el service los owna via dtor.
class WindowService : public IFrameHook {
public:
    WindowService(WindowManager*        wm,
                  Composer*            composer,
                  TimerServer*         ts,
                  ClientConnection*    cc,
                  ClipboardService*    clipboard,
                  DebugEventBus*       debugBus,
                  ISharedMemoryService* shmSvc);
    ~WindowService();

    //IFrameHook — invocado por Composer::buildFrame bajo g_stateMutex,
    //antes del snapshot. Drena _pendingCommits y aplica cada uno via
    //Window::commitPending (segura de mutar dims aquí — no hay render
    //en curso).
    void onBeforeBuildFrame() override;

    void setToolBar(MainToolBar* tb);

    void                createConnection(int clientFd);
    CreateWindowResult  createWindow(int clientFd, Grect& rect, int keyShared, int shmBytes);
    void                showWindow(int wid);
    void                resizeWindow(int wid);
    void                setCaption(int wid, const char* caption);
    void                setIconPath(int wid, const char* path);
    void                invalidateRect(int wid, Grect& rect);
    void                invalidateRects(int wid, const Grect* rects, int count);
    int                 createTimer(int wid, int intervalMs, bool periodic);
    void                destroyTimer(int timerId);
    void                commitClientResize(int wid, int seq);
    void                setOpacity(int wid, int opacity);
    void                destroyWindow(Window* w);

    ClipboardService*     clipboard()   const { return _clipboard;   }
    DebugEventBus*        debugBus()    const { return _debugBus;    }
    ISharedMemoryService* shmService()  const { return _shmService;  }
    //Accessors para el protocol: registrar handles en la HandleTable del
    //cliente y reobtener la Window por wid al crearla.
    ClientConnection*  clients()       const { return _clientConnection; }
    WindowManager*      windowManager() const { return _wm; }

private:
    WindowManager*     _wm;
    Composer*         _composer;
    TimerServer*       _timerServer;
    ClientConnection* _clientConnection;
    MainToolBar*      _toolBar;
    ClipboardService*     _clipboard;      //owned
    DebugEventBus*        _debugBus;       //owned
    ISharedMemoryService* _shmService;     //not owned — inyectado desde composition root

    //Cola de csResizeCommit del cliente. commitClientResize solo
    //encola aquí; onBeforeBuildFrame drena bajo g_stateMutex del
    //compositor, sin race con render. Guarda `wid` (no `Window*`)
    //para tolerar destroy concurrente — findById descarta obsoletos.
    struct PendingCommit { int wid; int seq; };
    Clist<PendingCommit*> _pendingCommits;
};

#endif
