#ifndef ISCHEDULER_H
#define ISCHEDULER_H

#include "../../defines/types.h"   //u32 (WaitReason opaco para blockCurrent)

class Thread;

//Motor del scheduler: dueño de las runqueues (ready/blocked) y del current.
//El algoritmo (round-robin, priority, CFS, ...) vive en ISchedulerPolicy que
//el scheduler consulta via hooks — la policy NUNCA toca listas ni current.
//El idle loop vive en el kernel (AdminProcess), no en el scheduler.
class IScheduler {
public:
    virtual ~IScheduler() {}

    //Se llama despues del ctor global, cuando el kernelHeap ya existe.
    //Impls tipicamente allocan aqui sus estructuras (colas, etc.).
    virtual void     initialize() = 0;

    // Ciclo de vida de threads en el scheduler
    virtual void     add(Thread*) = 0;
    virtual void     remove(Thread*) = 0;
    virtual void     wakeup(Thread*, int prio) = 0;
    //Saca `t` de la cola `blocked` si esta ahí. Atomico bajo blocked.lock().
    //Diferente de remove(): remove() busca en curr/blocked/ready sin lock
    //global — race entre listas. removeBlocked() sólo toca blocked, con
    //check+unlink en una sola sección crítica. Usado por SyncService::
    //cancelWait al terminar un thread.
    virtual void     removeBlocked(Thread* t) = 0;

    //Bloquea al thread actual: state=BLOCK + insercion atomica en `blocked`.
    //Contrato Fase 4c (unifica el antiguo t->block() + pushBlocked):
    //  - Se llama SOLO desde el thread que va a bloquearse (self-block).
    //  - Se llama con el lock del predicado tomado (Mutex::_lock,
    //    Semaphore::_lock, SyncService::_syncLock, ...); ANTES de soltarlo,
    //    para cerrar la ventana lost-wakeup entre "register waiter" y
    //    "schedule() -> deactivateCurrent()".
    //  - Tras esto el caller DEBE soltar su lock y llamar schedule().
    //La firma NO acepta Thread*: cross-thread block es incorrecto y ademas
    //el antiguo `block(Thread*)` era codigo muerto y peligroso (limpiaba
    //curr y rompia contextSwitch1). Verificado por KASSERT en
    //deactivateCurrent que state==BLOCK => schedNode.linked().
    virtual void     blockCurrent(u32 reason) = 0;

    // Estado
    virtual Thread* current() = 0;

    // ¿Hay algun thread runnable? (curr no BLOCK/ZOMBIE OR algo en ready).
    // O(1). Usado por c_page_fault/c_gp para decidir recovery vs kernelStopScreen.
    virtual bool     hasRunnable() = 0;

    // Primitivas del ciclo de context switch (expuestas para composicion externa,
    // p.ej. schelude que necesita meter el idle loop entre pickNext y activate)
    virtual void     deactivateCurrent() = 0;
    virtual Thread* pickNext() = 0;                 // 0 = no ready; kernel decide idle
    virtual void     activate(Thread*) = 0;

    // Tick del timer sobre el current. true = quantum expiro / preempt now
    virtual bool     tick() = 0;

    virtual void disablePreemption() = 0;
    virtual void enablePreemption()  = 0;
    virtual bool isPreemptionDisabled() const = 0;

    // Helper concreto: la composicion tipica de las 3 primitivas.
    Thread* schedule() {
        deactivateCurrent();
        Thread* next = pickNext();
        if (next) activate(next);
        return next;
    }
};

#endif
