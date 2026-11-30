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

#include "ThreadService.h"
#include "Thread.h"
#include "ThreadManager.h"
#include "Process.h"
#include "AdminProcess.h"
#include "IWaitManager.h"
#include "ISleepManager.h"
#include "../scheduler/IScheduler.h"
#include "../scheduler/SchedulerService.h"
#include "../sync/SyncService.h"
#include "../score.h"

extern KernelCore core;

void ThreadService::initialize(ThreadManager* atm, IScheduler* asched,
                               IWaitManager* awm, ISleepManager* aslm,
                               SchedulerService* aschedSvc, SyncService* async) {
    threads      = atm;
    scheduler    = asched;
    waitManager  = awm;
    sleepManager = aslm;
    schedSvc     = aschedSvc;
    sync         = async;
}

//----- Registro --------------------------------------------------------------

int ThreadService::addThread(Thread* thread) {
    int atid = threads->registerThread(thread);
    scheduler->add(thread);           //onCreate + añade a ready
    return atid;
}

int ThreadService::deleteThread(int atid) {
    Thread* thread = threads->getByTid(atid);
    if (!thread) return 0;
    core.adminProcess.terminateThread(thread);
    return atid;
}

Thread* ThreadService::getThread(int tid) {
    return threads->getByTid(tid);
}

bool ThreadService::isThreadAlive(Thread* t) {
    return threads->contains(t);
}

int ThreadService::threadCountFor(Process* p) {
    int n = 0;
    for (int i = 0; i < threads->count(); i++)
        if (threads->getItem(i)->process == p) n++;
    return n;
}

//----- pthread lifecycle -----------------------------------------------------

//Self-exit del thread actual sin tocar el proceso. Uso: kthread(self) sobre
//un thread secundario (main == exit proceso, va por killCurrentProcess).
//schedule() al final => nunca retorna al caller.
void ThreadService::killCurrentThread() {
    Thread* dying = scheduler->current();
    core.adminProcess.terminateThread(dying);
    schedSvc->schedule();
}

//pthread_exit del thread actual. Captura retval y despierta joiner si aplica.
//El thread pasa a ZOMBIE pero permanece en threads (allThreads) hasta que
//alguien lo joinee o lo detache — o hasta que se cree como detached, en cuyo
//caso se reap inmediatamente. mainThread → mata proceso completo (POSIX).
void ThreadService::exitCurrentThread(void* retval) {
    Thread* dying = scheduler->current();
    dying->setExitValue(retval);

    if (dying->getmainThred()) {
        core.adminProcess.killCurrentProcess();
        return;   //dead code
    }

    if (dying->isDetached()) {
        //Fire-and-forget: cleanup completo + reap.
        core.adminProcess.terminateThread(dying);
    } else {
        //Zombie joinable: cleanup lógico (deactivate) pero sigue en
        //threads para que joinThread pueda leer exitValue y hacer el reap.
        core.adminProcess.deactivateThread(dying);
        sync->notify(WAIT_JOIN, (u32) dying->gettid());
    }
    schedSvc->schedule();   //nunca retorna
}

//Fix SMP lost-wakeup: predicate wakes cuando el target es ZOMBIE o ya no existe
//(cancelado). El outer loop re-verifica todos los checks (EPERM, EDEADLK, etc)
//tras despertar.
struct _JoinWaitCtx { ThreadManager* threads; int tid; };
static bool _joinPredicate(void* ud) {
    _JoinWaitCtx* c = (_JoinWaitCtx*) ud;
    Thread* t = c->threads->getByTid(c->tid);
    if (!t) return true;   //target ya no existe (cancel/reap concurrente)
    return t->state == THREAD_ZOMBIE;
}
//Bloquea current hasta que target termine; entrega retval y hace reap.
bool ThreadService::joinThread(int tid, void** retval) {
    Thread* self = scheduler->current();
    while (true) {
        Thread* target = threads->getByTid(tid);
        if (!target)                          return false;   //ESRCH
        if (target->process != self->process) return false;   //EPERM
        if (target == self)                   return false;   //EDEADLK
        if (target->getmainThred())           return false;   //EINVAL
        if (target->isDetached())             return false;   //EINVAL

        if (target->state == THREAD_ZOMBIE) {
            if (retval) *retval = target->getExitValue();
            threads->unregisterThread(target);
            threads->enqueueZombie(target);   //reap en la proxima ctxsw
            return true;
        }
        //waitUntil evita lost-wakeup: entre el check de state y el wait, un
        //target->terminate() concurrente en otro CPU podria notify sin waiter
        //registrado.
        _JoinWaitCtx ctx = { threads, tid };
        sync->waitUntil(WAIT_JOIN, (u32) tid, _joinPredicate, &ctx);
        //Al retornar, el target puede haber terminado o haber sido cancelado —
        //repetimos la comprobacion desde el top.
    }
}

//Marca thread como detached. Si ya es zombie, dispara el reap.
bool ThreadService::detachThread(int tid) {
    Thread* target = threads->getByTid(tid);
    if (!target) return false;
    if (target->isDetached()) return true;   //idempotente
    target->setDetached();
    if (target->state == THREAD_ZOMBIE) {
        threads->unregisterThread(target);
        threads->enqueueZombie(target);
    }
    return true;
}

//pthread_cancel / kthread — mata target (posiblemente ajeno) con retval sentinel.
//Despierta joiners que esperen en WAIT_JOIN(tid).
bool ThreadService::cancelThread(int tid, void* retval) {
    Thread* target = threads->getByTid(tid);
    if (!target) return false;
    Thread* self = scheduler->current();
    if (target->process != self->process) return false;

    if (target->getmainThred()) {
        //Solo self-suicide del main termina el proceso. Killing main desde otro
        //thread no soportado (usar exit()).
        if (target != self) return false;
        core.adminProcess.killCurrentProcess();
        return true;   //dead code
    }

    target->setExitValue(retval);

    if (target == self) {
        exitCurrentThread(retval);
        return true;   //dead code
    }

    //Killing otro thread ajeno mismo proceso: deactivate + notify. Si el
    //target es detached, cleanup completo (unregister + enqueue); si es
    //joinable, queda en threads para que joinThread lo reap eventualmente.
    core.adminProcess.deactivateThread(target);
    sync->notify(WAIT_JOIN, (u32) tid);

    if (target->isDetached()) {
        threads->unregisterThread(target);
        threads->enqueueZombie(target);
    }
    return true;
}

//sched_yield — cede voluntariamente la CPU. schedule() hace deactivate+pickNext.
void ThreadService::yield() {
    schedSvc->schedule();
}
