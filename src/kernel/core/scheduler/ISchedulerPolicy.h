#ifndef ISCHEDULERPOLICY_H
#define ISCHEDULERPOLICY_H

#include "../../defines/types.h"

class Thread;

//Politica de scheduling — extraida del scheduler unificado para permitir
//swaps sin tocar Thread ni AdminProcess. Impl inicial: RoundRobinPolicy.
class ISchedulerPolicy {
public:
    virtual ~ISchedulerPolicy() {}

    //Setup inicial de accounting cuando el thread se registra (addThread).
    virtual void onCreate(Thread* t) = 0;

    //Justo antes de que el thread empiece a ejecutar (schelude picked it).
    virtual void onActivate(Thread* t) = 0;

    //Cuando el thread deja de ejecutar (preempted / blocked / killed).
    virtual void onDeactivate(Thread* t) = 0;

    //En cada tick del timer sobre el thread que corre.
    //Retorna true si la politica pide preemption inmediata.
    virtual bool onTick(Thread* t) = 0;
};

#endif
