#include "Semaphore.h"
#include "../score.h"
#include "../process/IWaitManager.h"
#include "../process/AdminProcess.h"
#include "../process/Thread.h"
#include "../scheduler/IScheduler.h"
#include "../scheduler/SchedulerService.h"
#include "../../defines/assert.h"   //KASSERT — invariantes de destruccion

extern KernelCore core;

Semaphore::Semaphore(int initialValue) {
    value   = initialValue;
    waiters = new List<Thread*>;
}

Semaphore::~Semaphore() {
    //Invariante: nadie puede destruir un Semaphore con waiters. Si dispara,
    //el owner del handle (SemaphoreObject) se libero antes de que los threads
    //bloqueados salieran de wait(), y estos quedan con state=BLOCK apuntando
    //a memoria liberada -> corrupcion en el proximo signal remoto o en la
    //limpieza de blocked. Politica correcta: cerrar handles despues de wake-all,
    //no antes. Aserto aqui para atrapar cualquier caller que rompa esto.
    KASSERT(waiters->count() == 0);
    delete waiters;
}

//Snapshot informativo. `value` se modifica bajo _lock por wait/tryWait/signal;
//leerlo sin lock es data race (aunque x86 haga la carga atomica a nivel bus,
//C++ no lo garantiza y perdemos ordenacion de memoria). No es primitiva de
//sincronizacion — TOCTOU si el caller razona "getValue()>0 => tryWait() OK".
int Semaphore::getValue() {
    _lock.lock();
    int v = value;
    _lock.unlock();
    return v;
}

//Fix SMP (Fase 3): critical section completo bajo _lock. Antes
//`value--` no era atomico y ademas el syncService.wait interno tenia
//race register+block vs dequeue+wake. Ahora seguimos el patron de Mutex:
//bajo _lock hacemos value-- + waiters.add + t->block + pushBlocked, y
//liberamos el lock ANTES de llamar schedule() (no queremos mantener
//SpinlockIrq a traves de un context switch).
void Semaphore::wait() {
    _lock.lock();
    if (value > 0) {
        value--;
        _lock.unlock();
        return;
    }
    value--;   //value < 0 despues de esto == nro de waiters bloqueados
    Thread* current = core.schedulerService.current();
    //Enlace inverso Thread→Semaphore: bajo _lock, atómico con waiters->add.
    //Consultado por SyncService::cancelWait si el thread muere antes de
    //despertar. Sin esto, un ~Semaphore posterior encuentra al thread en
    //waiters (KASSERT).
    current->waitTarget = this;
    waiters->add(current);
    core.schedulerService.getScheduler()->blockCurrent((u32) WAIT_SEMAPHORE);
    _lock.unlock();
    core.schedulerService.schedule();   //deactivateCurrent ve linked, skip push
}

bool Semaphore::tryWait() {
    _lock.lock();
    bool ok = value > 0;
    if (ok) value--;
    _lock.unlock();
    return ok;
}

void Semaphore::signal() {
    _lock.lock();
    value++;
    Thread* t = 0;
    if (waiters->count() > 0) {
        t = waiters->getFirst();
        waiters->removeFirst();
        //Limpia enlace inverso BAJO _lock, atómico con removeFirst. Fuera
        //del lock habría ventana para terminate() concurrente que aún viera
        //waitTarget=this y quisiera cancelar la cola (doble unlink).
        t->waitTarget = nullptr;
    }
    _lock.unlock();
    //Wake fuera del lock — evita mantener SpinlockIrq durante el wakeup
    //(que toma blocked.lock por dentro). Ademas t esta garantizado en
    //blocked (wait() lo pusheo bajo _lock), asi que scheduler->wakeup
    //no puede perder el evento.
    if (t) core.syncService.wakeThread(t, ADP_PRIORITY_LOW);
}

//IWaitTarget: desregistra `t` (thread muriendo) de la lista privada.
//Set-atomically waitTarget=nullptr y compensa value++ para deshacer el
//value-- del wait() de este waiter. Idempotente: si `t` ya no está en
//waiters (fue despertado antes por signal), no-op.
void Semaphore::cancelWait(Thread* t) {
    _lock.lock();
    if (waiters->indexOf(t) != -1) {
        waiters->remove(t);
        t->waitTarget = nullptr;
        value++;
    }
    _lock.unlock();
}
