#include "WindowSubsystem.h"
#include "../WindowManager/WindowManager.h"
#include "../OverlayManager/OverlayManager.h"
#include "../Services/windows/WindowEventBus.h"
#include "../Services/windows/WindowService.h"
#include "../Services/clipboard/ClipboardService.h"
#include "../Services/debug/DebugEventBus.h"
#include "../Services/interface/ISharedMemoryService.h"
#include "../Composer/Composer.h"
#include "../Services/events/EventQueue.h"
#include "../Services/events/TimerServer.h"
#include "../Services/ClientConnection.h"

WindowSubsystem::WindowSubsystem(IWindowTransport*     transport,
                                 IVideoOutput*         videoOutput,
                                 IDecorationTheme*     decoTheme,
                                 ICursorTheme*         cursorTheme,
                                 ISharedMemoryService* shmSvc,
                                 ISynchronization*     sync,
                                 int                   serverPid) {
    //Orden segun grafo de dependencias reales.
    _bus        = new WindowEventBus();
    _wm         = new WindowManager(_bus);
    _overlayMgr = new OverlayManager(_wm);
    _composer   = new Composer(_wm, videoOutput, decoTheme, cursorTheme, sync);
    //Wire-up cruzado WM↔composer — se llama UNA vez tras crear ambos.
    _wm->setCompositorSink(_composer);
    _wm->setCursorManager(_composer->cursor());
    //Bus-wireup: composer publica WindowInvalidated en cada damage per-frame.
    _composer->setEventBus(_bus);

    _queue    = new EventQueue(sync);
    _timers   = new TimerServer(_queue, sync);
    _clients  = new ClientConnection(serverPid, sync);

    _clip     = new ClipboardService(transport, _clients, shmSvc);
    _dbus     = new DebugEventBus(transport, _clients);

    _service  = new WindowService(_wm, _composer, _timers, _clients, _clip, _dbus, shmSvc);
    //WindowService implementa IFrameHook — el composer invoca
    //onBeforeBuildFrame antes del snapshot para aplicar csResizeCommit
    //encolados sin race con render.
    _composer->setFrameHook(_service);
}

WindowSubsystem::~WindowSubsystem() {
    //_service owna _clip y _dbus (los borra en su dtor). Borrar service antes
    //que composer (service->_composer es referencia) y antes que WM.
    //OverlayManager antes que WM (referencia _wm en su dtor via removeOverlay).
    delete _service;
    delete _timers;
    delete _queue;
    delete _clients;
    delete _composer;
    delete _overlayMgr;
    delete _wm;
    delete _bus;
}

WindowService*     WindowSubsystem::service()          const { return _service;    }
WindowManager*     WindowSubsystem::windowManager()    const { return _wm;         }
OverlayManager*    WindowSubsystem::overlayManager()   const { return _overlayMgr; }
Composer*         WindowSubsystem::composer()         const { return _composer;   }
WindowEventBus*    WindowSubsystem::eventBus()         const { return _bus;        }
EventQueue*        WindowSubsystem::eventQueue()       const { return _queue;      }
TimerServer*       WindowSubsystem::timerServer()      const { return _timers;     }
ClientConnection* WindowSubsystem::clientConnection() const { return _clients;    }
