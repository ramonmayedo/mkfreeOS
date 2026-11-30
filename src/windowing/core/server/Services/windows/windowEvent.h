#ifndef WINDOWEVENT_H
#define WINDOWEVENT_H

//Eventos de ciclo de vida de ventanas. NO se confunden con InputEvent (que
//viene del hardware via EventServer/EventDispatcher). Un WindowEvent es
//consecuencia del estado del WindowManager.
enum WindowEventType {
    WindowCreated,
    WindowActivated,
    WindowMinimized,
    WindowClosed,
    WindowMoved,      //placeholder — no se publica todavia
    WindowResized,    //placeholder — no se publica todavia
    WindowInvalidated //cliente invalidó contenido; suscriptores refrescan derivados
};

//Payload minimo. Se referencia por windowId (int) en lugar de Window* porque
//un WindowClosed puede publicarse cuando el objeto ya fue borrado.
struct WindowEvent {
    WindowEventType type;
    int             windowId;
};

#endif
