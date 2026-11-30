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

#ifndef THREAD_H
#define THREAD_H
#include "../../architecture/IArchThreadContext.h"
#include "../memory/VmConstants.h"
#include "../../libs/collections/IntrusiveList.h"
#include "Process.h"

class Thread;   //forward para el node embedded
class IWaitTarget;   //forward — Semaphore/Mutex heredan de esta interfaz

//Tamaño de la pila de kernel per-thread. KERNEL_STACK_PAGES se deriva para
//mantener alloc/free simetricos sin duplicar el "2" magico.
#define KERNEL_STACK_SIZE  (8 * 1024)
#define KERNEL_STACK_PAGES (KERNEL_STACK_SIZE / VM_PAGE_SIZE)

class Thread {
public:
    Thread(IArchThreadContext* ctx, Process *parent, bool ismainThread);
    //Marca el thread como BLOCK y registra el filtro. NO invoca al scheduler
    //-- la orquestacion "block + reschedule" vive en AdminProcess::sendState.
    void block(u32 filtro);
    IArchThreadContext* context;   //dueno del context arch-especifico
    int waitSignal;
    int state;
    u32 wakeupTick;
    ControlTime controlTime;
    Process *process;
    //--- Kernel stack per-thread (para refactor de scheduling con call chain preservada) ---
    u8 *kernelStack;        //Base de la pila (allocada en el heap del kernel)
    u64 kernelStackTop;     //Top de la pila (rsp0/esp0 para el TSS)
    u64 kesp;               //Kernel RSP/ESP guardado en cada context switch
    //Snapshot del CR3 al ser preempted — permite restaurar el AS "activo" del
    //thread aunque otro thread del MISMO proceso haya cambiado CR3 en medio
    //(caso típico: ElfImageBuilder::build activando temporalmente el AS del hijo).
    //0 = usar process->addressSpace (fallback para threads recién creados).
    void* savedCr3;
    //Wait state embebido — cero heap alloc cuando un thread se duerme.
    //Válido cuando el thread está BLOCKED en algún WaitReason. `waitNode`
    //enlaza en `WaitManager::waiters` (LockedIntrusiveList); `waitReason` y
    //`waitObject` describen qué está esperando. `waitNode.linked() == true`
    //↔ el thread está enlazado en el WaitManager.
    IntrusiveNode<Thread> waitNode;
    u32                   waitReason;
    u32                   waitObject;
    //Enlace en `Scheduler::ready[cpuId]` O `Scheduler::blocked` (mutuamente
    //excluyente — un thread está en 1 sola cola a la vez, o en ninguna si
    //es `curr`). Reusable entre ambas listas: block/wakeup mueven el thread
    //vía remove-de-una + pushBack-a-la-otra.
    IntrusiveNode<Thread> schedNode;
    //Fase 3a-2b v2: CPU dueño del runqueue donde vive este thread. Set en
    //Scheduler::add (round-robin) y NUNCA migra (sin load balancing aún).
    //Wakeups cross-CPU respetan este valor: reencolan a ready[cpuId], no al
    //ready del waker.
    u32 cpuId;
    //Fase 4d SMP: CPU responsable de reap del zombie. Set en enqueueZombie
    //al `cpuId` del thread (dueño del runqueue = dueño de la stack en TLB).
    //`reapZombies(cpuId)` solo destruye zombies con `deathCpu == cpuId`, así
    //el CPU que aún puede tener la kernel stack cacheada en su TLB es el que
    //libera las páginas — evita el race cross-CPU (unmap en CPU_A mientras
    //CPU_B sigue usando TLB stale de esa stack) que causaba triple fault al
    //siguiente `mov cr3` (TLB flush) en la stack del thread saliente.
    //-1 = no encolado como zombie aún.
    int deathCpu;
    //Enlace en `SleepManager::sleepers`. `wakeupTick` (arriba) marca cuándo
    //despertar. Ortogonal a schedNode/waitNode.
    IntrusiveNode<Thread> sleepNode;
    //Enlace en la wait queue de UN Mutex concreto (per-Mutex, no global).
    //Disjunto de waitNode (WaitManager global) y schedNode (ready/blocked).
    //Válido cuando el thread está BLOCKED con reason=WAIT_MUTEX.
    IntrusiveNode<Thread> mutexWaitNode;
    //Non-null ⇔ el thread está registrado en la cola privada de este target
    //(Semaphore, Mutex, o futuros primitives con cola privada). Set/cleared
    //por el propio primitive BAJO su _lock — atómico con la modificación
    //de su waitQueue. Consultado por SyncService::cancelWait al terminar
    //el thread para desregistrarlo sin recorrer todos los sync objects.
    IWaitTarget* waitTarget;
    int gettid();
    void settid(int atid);
    void setmainThread();
    bool getmainThred();
    void onActivate();
    //Muerte logica: marca ZOMBIE + limpieza (state, signals, ...). NO libera
    //memoria — el reap fisico lo hace ~Thread() cuando el scheduler cambia
    //fuera de esta kernel stack.
    void terminate();
    //pthread: retval capturado en pthread_exit + flag de detached (fire-and-forget).
    void  setExitValue(void* v) { exitValue = v; }
    void* getExitValue() const  { return exitValue; }
    void  setDetached()         { detached = true; }
    bool  isDetached() const    { return detached; }
    ~Thread();
private:
    int tid;

    bool  mainThread;
    void* exitValue;
    bool  detached;
};

#endif

