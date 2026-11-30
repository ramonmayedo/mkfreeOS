#include "Mutex.h"
#include "../../architecture/arch.h"
#include "../../core/score.h"
#include "../process/IWaitManager.h"
#include "../process/AdminProcess.h"
#include "../process/Thread.h"
#include "../scheduler/IScheduler.h"
#include "../scheduler/SchedulerService.h"

extern Arch       arch;
extern KernelCore core;

Mutex::Mutex() : locked(false), waitQueue(&Thread::mutexWaitNode) {}

void Mutex::initialize() {
    //waitQueue es intrusive, sin allocation — no hay nada que preparar.
    //Metodo mantenido por compat con IMutex::initialize().
    locked = false;
}

//Fix SMP (Fase 3): todo el critical section (locked + waitQueue + estado
//del thread + push a blocked) corre bajo `_lock` (SpinlockIrq — safe
//cross-CPU). Antes usabamos saveDisable/restore que solo desactiva IRQs
//en el CPU local — dos CPUs podian ejecutar lock() en paralelo, ambos
//veian locked=false y ambos "adquirian". Ademas, un unlock concurrente
//podia llamar wakeThread antes de que el waiter llegara a t->block(),
//perdiendo el wakeup (Scheduler::wakeup no-op si state!=THREAD_BLOCK).
//
//Ahora: block+pushBlocked ocurren bajo _lock, asi un unlock que entra
//despues ve state=BLOCK y schedNode.linked=true, y su wakeup funciona.
void Mutex::lock() {
    _lock.lock();
    if (!locked) {
        locked = true;
        _lock.unlock();
        return;
    }
    Thread* current = core.schedulerService.current();
    //Enlace inverso Thread→Mutex bajo _lock — consultado por SyncService::
    //cancelWait al morir el thread. Sin esto, un thread muerto queda con
    //su mutexWaitNode.linked=true en waitQueue → dangling en el próximo
    //unlock (popFront devuelve un puntero a memoria libre).
    current->waitTarget = this;
    waitQueue.pushBack(current);                                        //O(1), sin heap
    core.schedulerService.getScheduler()->blockCurrent((u32) WAIT_MUTEX); //state=BLOCK + push a blocked
    _lock.unlock();
    core.schedulerService.schedule();                                   //deactivateCurrent ve linked, skip push
}

void Mutex::unlock() {
    _lock.lock();
    Thread* t = 0;
    if (!waitQueue.empty()) {
        t = waitQueue.popFront();
        //Limpia enlace inverso BAJO _lock, atómico con popFront. Fuera del
        //lock habría race con terminate() concurrente que aún viera
        //waitTarget=this.
        t->waitTarget = nullptr;
        //locked sigue true — pasamos ownership al que despertamos.
    } else {
        locked = false;
    }
    _lock.unlock();
    if (t) core.syncService.wakeThread(t, ADP_PRIORITY_LOW);
}

//IWaitTarget: desregistra `t` (thread muriendo) de waitQueue. Sin contador
//que compensar. Si `t` era el DUEÑO del mutex (no waiter), no-op — el mutex
//queda locked; el proceso entero está muriendo y se destruirá pronto.
//Idempotente: si `t` no está en waitQueue, no-op.
void Mutex::cancelWait(Thread* t) {
    _lock.lock();
    if (t->mutexWaitNode.linked()) {
        waitQueue.remove(t);
        t->waitTarget = nullptr;
    }
    _lock.unlock();
}

bool Mutex::tryLock() {
    _lock.lock();
    bool ok = !locked;
    if (ok) locked = true;
    _lock.unlock();
    return ok;
}
