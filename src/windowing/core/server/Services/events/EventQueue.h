#ifndef EVENTQUEUE_H
#define EVENTQUEUE_H

#include <basics/list.h>
#include "Event.h"
#include "../interface/ISynchronization.h"

// FIFO thread-safe de IEvent*.
//
// Productores: múltiples threads pueden hacer push() simultáneamente.
// Consumidor: EventDispatcher, único consumidor.
//
// Ownership:
//   - push() transfiere la propiedad del evento a la cola.
//   - pop()/popBlocking() transfieren la propiedad al caller.
//   - El caller debe hacer delete del evento.
//
// pop() no bloquea y retorna 0 si la cola está vacía.
// popBlocking() espera mediante semáforo hasta que haya un evento.
class EventQueue {
public:
    explicit EventQueue(ISynchronization* sync);
    ~EventQueue();

    void    push(IEvent* ev);
    IEvent* pop();
    IEvent* popBlocking();

private:
    Clist<IEvent*>  _queue;
    IMutex*         _mutex;   //owned
    ISemaphore*     _sem;     //owned
};

#endif
