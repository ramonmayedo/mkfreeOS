#ifndef SEMAPHORE_H
#define SEMAPHORE_H
#include "ISemaphore.h"
#include "IWaitTarget.h"
#include "Spinlock.h"
#include "../../libs/collections/List.h"

class Thread;

//Recurso kernel del semaforo. Se instancia dentro de un SemaphoreObject
//(handle per-proceso, refcounted).
//
//Fix SMP (Fase 3): value + waiters + estado del thread manejados bajo
//_lock (SpinlockIrq). Antes: `value--`/`value++` sin proteccion, y el
//wait/notify via WaitManager tenia race register+block vs dequeue+wake.
//Ahora: waiters list interno + pushBlocked bajo _lock cierran la
//ventana lost-wakeup del mismo modo que Mutex.
//
//Fase 4d: hereda IWaitTarget. Al terminar un thread bloqueado en este
//semaphore, SyncService::cancelWait -> Semaphore::cancelWait lo desregistra
//de `waiters` y compensa `value`.
class Semaphore : public ISemaphore, public IWaitTarget {
public:
    explicit Semaphore(int initialValue = 1);
    ~Semaphore();
    //wait() NO es llamable desde IRQ context: puede bloquear y llama a
    //schedule() (context switch). Desde IRQ context usar tryWait().
    void wait()    override;
    bool tryWait() override;
    //signal() SI es safe desde IRQ context: solo toca _lock + wakeThread,
    //y wakeThread -> Scheduler::wakeup usa SpinlockIrq (salva/deshabilita
    //IF), asi que no re-entra por IRQ ni corrompe el critical section.
    void signal()  override;
    int  getValue() override;
    //IWaitTarget: desregistra `t` de la lista privada e incrementa value
    //para compensar el value-- del wait() de este waiter. Idempotente.
    void cancelWait(Thread* t) override;
private:
    int            value;
    List<Thread*>* waiters;
    SpinlockIrq    _lock;
};

#endif
