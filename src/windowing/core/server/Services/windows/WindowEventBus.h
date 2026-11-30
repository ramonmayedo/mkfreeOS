#ifndef WINDOWEVENTBUS_H
#define WINDOWEVENTBUS_H
#include "../interface/IWindowEventListener.h"
#include <basics/list.h>

//Bus de eventos de ventana. Vive dentro de WindowServer como servicio.
//WM publica; suscriptores (toolbar, taskswitcher, logger, ...) consumen.
//
//Threading: el caller (WM.publish desde reader/dispatcher thread) tiene
//g_stateMutex tomado. Los listeners heredan ese contrato — NO re-lockear.
//No hay unsubscribe por ahora — los listeners viven mientras vive el server.
class WindowEventBus {
public:
    WindowEventBus();
    ~WindowEventBus();
    void subscribe(IWindowEventListener* listener);
    void publish(WindowEvent& ev);
private:
    Clist<IWindowEventListener*>* _listeners;
};

#endif
