#ifndef EVENTSERVER_H
#define EVENTSERVER_H

#include <Services/events/EventQueue.h>

//Clase-holder simple con lo que los threads de input necesitan:
//  - fds de mouse/keyboard (abiertos por main).
//  - puntero a la queue del server donde publican los IEvent*.
//
//NADA MAS. Los threads son funciones sueltas (ver EventServer.cpp) que
//acceden al puntero global `eventServer` (declarado en main.cpp) — mismo
//patron que el renderThread accede al global `windowServer`. No conocen
//WindowManager / Composer / ventanas / clientes / sockets.
class EventServer {
public:
    int         mouseFd;
    int         keyboardFd;
    EventQueue* eventQueue;
};

//Firma compatible con cthread(...) — el void* se ignora (analogo a renderThread).
void* mouseThread(void*);
void* keyboardThread(void*);

#endif
