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

#ifndef SYNC_SERVICE_H
#define SYNC_SERVICE_H

#include "../../defines/types.h"
#include "../process/IWaitManager.h"
#include "Spinlock.h"

class Thread;
class ThreadManager;
class IScheduler;
class SchedulerService;
class ISemaphoreObject;

//Servicio de sincronizacion — wait/notify, block/wake, cond. Orquesta
//waitManager (registro) + scheduler (block/wake) + schedulerService (schedule).
class SyncService {
public:
    void initialize(IWaitManager* wait, IScheduler* sched,
                    SchedulerService* schedSvc, ThreadManager* threads);

    // Wait/notify — primitivas base
    void wait  (Thread* t, WaitReason reason, u32 object);
    void notify(WaitReason reason, u32 object);

    //Wait CV-style con predicate. Chequea el predicate BAJO _syncLock:
    //  - Si true, retorna sin bloquear (no hay que esperar).
    //  - Si false, registra waiter + block atomicamente, luego schedule.
    //Al despertar, loop: re-chequea predicate.
    //
    //Fix SMP: elimina el lost-wakeup del patron clasico "check(); wait()"
    //donde el check corre fuera del lock que serializa notify. Un notify
    //concurrente en otro CPU espera _syncLock, ve al waiter registrado, y
    //no pierde el wakeup.
    //
    //Ownership: userdata debe seguir vivo mientras waitUntil no retorne.
    //Se usa tipicamente con un struct en stack del caller (que sigue vivo
    //hasta que la funcion retorne, incluso a traves de schedule()).
    void waitUntil(WaitReason reason, u32 object,
                    bool (*predicate)(void*), void* userdata);

    //Cleanup completo al terminar un thread. Deshace TODAS las inscripciones
    //de espera de `t`: cola privada de IWaitTarget (Semaphore/Mutex), cola
    //global de WaitManager (IPC/join/socket), y Scheduler::blocked. Cada
    //estructura se limpia bajo su propio lock; el orden minimiza el tiempo
    //en el que `t` es visible como "waiter válido" a signaler concurrentes.
    void cancelWait(Thread* t);

    // Scheduler ops — despertar (block se hace vía wait/condWait bajo _syncLock;
    // no exponemos blockThread suelto porque violaria el invariante
    // state==THREAD_BLOCK => schedNode.linked() sin coordinacion externa).
    int  wakeThread (Thread* t, int priority);

    // Cond — pthread_cond_wait/signal/broadcast
    bool condWait     (u32 condAddr, ISemaphoreObject* mutex);
    void condSignal   (u32 condAddr);
    void condBroadcast(u32 condAddr);

private:
    IWaitManager*     waitManager;
    IScheduler*       scheduler;
    SchedulerService* schedSvc;
    ThreadManager*    threads;      //para wakeThread's contains() check

    //Fix SMP (Fase 4a): mismo patron que Mutex/Semaphore de Fase 3.
    //Coordina wait/notify entre CPUs para eliminar la race
    //register+block-vs-dequeue+wakeup. Cubre WAIT_INPUT, WAIT_SOCKET_*,
    //WAIT_IPC_MESSAGE, WAIT_JOIN, WAIT_COND, WAIT_PROCESS_EXIT.
    //
    //Orden global de adquisicion de locks (evita deadlock cross-CPU):
    //  _syncLock  ->  {Mutex,Semaphore}::_lock  ->  Scheduler::blocked.lock
    //             ->  Scheduler::ready[cpu].lock
    //Ningun caller debe tomar _syncLock estando en posesion de cualquiera
    //de los otros. Los servicios de Mutex/Semaphore NUNCA llaman a
    //SyncService desde dentro de su propio _lock (Mutex/Semaphore sueltan
    //su _lock antes de wakeThread, y wait/pushBlocked no involucra a
    //_syncLock desde alli).
    SpinlockIrq       _syncLock;
};

#endif
