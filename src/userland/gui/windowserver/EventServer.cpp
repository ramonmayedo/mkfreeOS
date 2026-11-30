#include "EventServer.h"
#include <Services/events/Event.h>
#include <input.h>
#include <unistd.h>

extern EventServer* eventServer;   //vive en main.cpp

void* mouseThread(void*) {
    while (true) {
        SmouseMap sm;
        int n = read(eventServer->mouseFd, &sm, sizeof(sm));
        if (n <= 0) continue;
        //Solo lee y empuja el paquete envuelto en MouseEvent. NO conoce
        //composer, cursor, ni ventanas — el server hace todo eso al despachar.
        eventServer->eventQueue->push(new MouseEvent(
            sm.dx, sm.dy, sm.dz, (eMauseButton) sm.buttons));
    }
    return 0;
}

void* keyboardThread(void*) {
    while (true) {
        InputEvent ev;
        int n = read(eventServer->keyboardFd, &ev, sizeof(ev));
        if (n <= 0) continue;
        //Solo lee y empuja los campos crudos. La traduccion keycode →
        //codepoint la hace el server en deliver() con KeyboardLayout.
        eventServer->eventQueue->push(new KeyEvent(
            ev.code, ev.value, ev.type == INPUT_KEY_PRESS));
    }
    return 0;
}
