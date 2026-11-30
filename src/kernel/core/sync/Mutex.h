#ifndef MUTEX_H
#define MUTEX_H
#include "IMutex.h"
#include "IWaitTarget.h"
#include "Spinlock.h"
#include "../../libs/collections/IntrusiveList.h"

class Thread;

//Mutex kernel — protege secciones criticas via IRQ-disable + wait queue.
//Semantica owner-passing en unlock: el thread despierto ya recibe el lock,
//no necesita re-competir. Sin recursion.
//
//USO desde IRQ context: NO llamar lock() dentro de una IRQ (podria bloquear
//al idle thread para siempre). tryLock() es seguro desde IRQ.
//
//Fase 4d: hereda IWaitTarget. Al terminar un thread bloqueado en este
//mutex, SyncService::cancelWait -> Mutex::cancelWait lo desregistra de
//waitQueue.
class Mutex : public IMutex, public IWaitTarget {
public:
    Mutex();
    void initialize();

    void lock()    override;
    void unlock()  override;
    bool tryLock() override;

    //IWaitTarget: desregistra `t` de la wait queue. Sin contador que
    //compensar (`locked` no cuenta waiters). Idempotente.
    void cancelWait(Thread* t) override;

private:
    bool                  locked;
    //Wait queue intrusive sobre Thread::mutexWaitNode — O(1) push/pop, cero
    //heap alloc bajo el SpinlockIrq. Init con &Thread::mutexWaitNode en el
    //ctor (Mutex.cc) porque aqui solo hay forward-decl de Thread.
    IntrusiveList<Thread> waitQueue;
    //Fix SMP (Fase 3): protege locked + waitQueue + coordina con unlock/lock
    //en otro CPU. Antes se usaba saveDisable/restore (solo local CPU) —
    //dos CPUs veian locked=false simultaneamente y ambos "adquirian".
    SpinlockIrq           _lock;
};

#endif
