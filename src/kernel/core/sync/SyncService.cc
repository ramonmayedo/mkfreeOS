/*Copyright (C) 2019  Ramón Mayedo Morales (mkfreeos@gmail.com)

This program is free software: you can redistribute it and/or modify
it under the terms of the GNU General Public License as published by
the Free Software Foundation, either version 3 of the License, or
(at your option) any later version.

This program is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU General Public License for more details.

You should have received a copy of the GNU General Public License
along with this program.  If not, see <http://www.gnu.org/licenses/>
*/

#include "SyncService.h"
#include "IWaitTarget.h"                //cancelWait dispatch a Semaphore/Mutex
#include "ISemaphoreObject.h"
#include "../process/Thread.h"
#include "../process/ThreadManager.h"
#include "../process/AdminProcess.h"    //ADP_PRIORITY_LOW
#include "../scheduler/IScheduler.h"
#include "../scheduler/SchedulerService.h"
#include "../../architecture/arch.h"
#include "../../defines/assert.h"       //KASSERT — self-block invariant

extern Arch arch;

void SyncService::initialize(IWaitManager* awm, IScheduler* asched,
                             SchedulerService* aschedSvc, ThreadManager* atm) {
    waitManager = awm;
    scheduler   = asched;
    schedSvc    = aschedSvc;
    threads     = atm;
}

//Orquesta: registra intent + bloquea + cede CPU. WaitManager solo mantiene
//la lista; scheduler cambia el estado; SyncService conecta ambos.
//
//Fix SMP (Fase 4a): mismo patron que Mutex/Semaphore (Fase 3).
//register + block + pushBlocked atomicos bajo _syncLock. Un notify
//concurrente en otro CPU espera _syncLock; cuando entra, el waiter ya
//esta en `blocked` list con state=BLOCK, asi wakeup() lo encuentra y
//no hay lost wakeup.
//
//NO usar scheduler->block(t) — limpia curr y contextSwitch1 recibe
//prev=NULL, no guarda kesp -> orfanato de thread (bug de Fase 2 fallida).
//pushBlocked() solo empuja a blocked; deactivateCurrent() skip push si
//ya linked.
void SyncService::wait(Thread* t, WaitReason reason, u32 object) {
    //Contrato Fase 4c: self-block. La firma sigue aceptando Thread* por
    //compat con callers actuales, pero blockCurrent asume que es el thread
    //actual del CPU — aserto explicito por si algun caller futuro rompe la
    //asuncion pasando otro Thread*.
    KASSERT(t == schedSvc->current());
    _syncLock.lock();
    waitManager->registerWait(t, reason, object);
    scheduler->blockCurrent((u32) reason);   //state=BLOCK + push a blocked (atomico)
    _syncLock.unlock();
    schedSvc->schedule();                    //deactivateCurrent skip push
}

//CV-style: chequea predicate atomicamente bajo _syncLock. Si false, registra
//waiter + block. Loop hasta que predicate retorne true. Sin lost wakeup: un
//notify concurrente en otro CPU espera _syncLock; cuando entra, el waiter ya
//esta registrado (si el predicate era false) o no habia wait (si true).
//
//Reemplazo del patron viejo "check(); if(!ok) wait();" que dejaba una
//ventana entre el check y el wait donde un notify podia perderse.
void SyncService::waitUntil(WaitReason reason, u32 object,
                             bool (*predicate)(void*), void* ud) {
    Thread* t = schedSvc->current();
    KASSERT(t != 0);
    for (;;) {
        _syncLock.lock();
        if (predicate(ud)) {
            _syncLock.unlock();
            return;
        }
        waitManager->registerWait(t, reason, object);
        scheduler->blockCurrent((u32) reason);   //state=BLOCK + push atomico
        _syncLock.unlock();
        schedSvc->schedule();                     //cede CPU; retorna al despertar
        //Al retornar de schedule, alguien nos hizo wakeup. Re-chequear predicate.
    }
}

//Orquesta: extrae waiter matching + wakeThread. No-op si no habia.
//El wake real vive en Scheduler — waitManager solo saca de la cola.
//
//Fix SMP (Fase 4a): dequeue + wakeup bajo _syncLock. Coordinado con
//wait() en otro CPU para eliminar lost wakeup.
void SyncService::notify(WaitReason reason, u32 object) {
    Thread* t = 0;
    _syncLock.lock();
    if (waitManager->dequeueWaiter(reason, object, &t))
        wakeThread(t, ADP_PRIORITY_LOW);
    _syncLock.unlock();
}

//Deshace TODAS las inscripciones de espera de `t`. Llamado por
//Thread::terminate. Orden:
//  1) target->cancelWait(t): saca de cola privada (Semaphore/Mutex) BAJO
//     el _lock del target. El target limpia t->waitTarget = nullptr en la
//     misma sección crítica, evitando la ventana de race unlink-vs-clear.
//  2) waitManager->removeThread(t): limpia WaitManager global (IPC/join/socket).
//  3) scheduler->removeBlocked(t): saca del Scheduler::blocked bajo su lock.
//
//No hay _syncLock aquí: cada estructura usa su propio lock (target->_lock,
//waitManager interno, scheduler::blocked.lock). Un signal/notify concurrente
//que llegue tarde no encuentra al thread en su cola → no-op benigno.
void SyncService::cancelWait(Thread* t) {
    IWaitTarget* target = t->waitTarget;
    if (target) target->cancelWait(t);   //también limpia t->waitTarget bajo su lock
    waitManager->removeThread(t);
    scheduler->removeBlocked(t);
}

int SyncService::wakeThread(Thread* t, int priority) {
    if (!threads->contains(t)) return -1;
    if (t->state == THREAD_ZOMBIE) return -1;   //no despertar threads marcados para destruir
    scheduler->wakeup(t, priority);   //no-op si no esta blocked
    return t->gettid();
}

//pthread_cond_wait — atomicidad completa dentro del kernel:
//  1) unlock del mutex asociado (mutex->signal)
//  2) registrar wait en la cola WAIT_COND
//  3) state=BLOCK + pushBlocked (visible a condSignal remoto)
//  4) soltar _syncLock, ceder CPU con schedule()
//  5) al despertar: re-lock del mutex antes de retornar (POSIX)
//
//Fix SMP (Fase 4b): (1)-(3) bajo _syncLock — antes usaba saveDisable/
//restore manual (legado single-CPU) que NO cubria a otros CPUs. Un
//condSignal concurrente en otro CPU esperaba nada y podia vaciar la
//cola antes de que registerWait/block se completaran -> lost wakeup.
//Ademas ahora pushBlocked(self) es obligatorio: el invariante
//state==THREAD_BLOCK => schedNode.linked() (verificado por KASSERT en
//Scheduler::deactivateCurrent) impide llegar a schedule() sin push.
//
//Nested locks bajo _syncLock: Semaphore::_lock (via mutex->signal, se
//suelta antes del wakeThread interno) y Scheduler::blocked.lock (via
//pushBlocked). Consistente con el orden global documentado en el header.
bool SyncService::condWait(u32 condAddr, ISemaphoreObject* mutex) {
    if (!mutex) return false;
    Thread* self = schedSvc->current();

    _syncLock.lock();
    mutex->signal();                                    //unlock del mutex asociado
    waitManager->registerWait(self, WAIT_COND, condAddr);
    scheduler->blockCurrent((u32) WAIT_COND);           //state=BLOCK + push a blocked (atomico)
    _syncLock.unlock();
    schedSvc->schedule();                               //deactivateCurrent skip push

    mutex->wait();                                      //POSIX: retorno con mutex adquirido
    return true;
}

//pthread_cond_signal — despierta 1 waiter en el cond.
void SyncService::condSignal(u32 condAddr) {
    notify(WAIT_COND, condAddr);
}

//pthread_cond_broadcast — despierta a TODOS los waiters en el cond.
//Fix SMP (Fase 4a): loop dequeue+wake bajo _syncLock, mismo motivo que notify.
void SyncService::condBroadcast(u32 condAddr) {
    Thread* t;
    _syncLock.lock();
    while (waitManager->dequeueWaiter(WAIT_COND, condAddr, &t))
        wakeThread(t, ADP_PRIORITY_LOW);
    _syncLock.unlock();
}
