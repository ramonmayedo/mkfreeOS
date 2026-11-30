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

#ifndef ADMINPROCESS_H
#define ADMINPROCESS_H
#include "../../libs/collections/List.h"
#include "Process.h"
#include "Thread.h"
#include "ThreadManager.h"
#include "ProcessManager.h"
#include "../scheduler/ISchedulerPolicy.h"
#include "../scheduler/IScheduler.h"
#include "../ipc/MessageQueueIpc.h"
#include "../syscall/SyscallContext.h"
#include "IWaitManager.h"
#include "ISleepManager.h"
#include "../../architecture/IArchEventHandler.h"

class IProcessImageBuilder;

#define THREAD_RUN    0x0
#define THREAD_READY  0x1
#define THREAD_BLOCK  0x2
#define THREAD_ZOMBIE 0x3   //muerte logica: no participa en scheduling, pendiente de reap

#define ADP_PRIORITY_LOW   0x0
#define ADP_PRIORITY_HIGHT 0x1

#define cmdSleep 200

enum priorityAdminProcess {
    priorityVeryHight = 50, priorityLow = 15, priorityHight = 40, priorityVeryLow = 1,
    priorityNormal = 25
};

//Punto de entrada del subsistema procesos/threads/scheduling. Refactor:
//el ciclo de vida de threads vivió aqui hasta que se extrajo a
//ThreadService/SyncService/SchedulerService/IpcService (miembros de KernelCore).
//AdminProcess se queda con:
//  - ownership de los managers concretos (threads, processes, ipc, waitMgr, sleepMgr, scheduler).
//  - process lifecycle (create/kill/get/processTable).
//  - timer + sleep (ligado al IRQ del timer, que se registra aqui).
//  - IArchEventHandler overrides (onPageFault/onException/onSyscall/saveCurrentContext).
class AdminProcess : public IArchEventHandler {
public:
    AdminProcess();
    void initialize();

    // Process lifecycle
    int       createProcess(IProcessImageBuilder* builder, int priority);
    Process*  getProcess(int pid);
    ProcessManager* processTable();
    void      killCurrentProcess();

    // Kernel task — thread residente en anillo 0 sobre el kernelProcess singleton.
    // Retorna tid. La funcion recibe `arg` via cdecl.
    int       createKernelTask(void (*fn)(void*), void* arg, int priority);
    Process*  getKernelProcess() { return kernelProcess; }

    // Timer + sleep
    void      tick();
    void      sleep(Thread* t, u32 ticks);
    u64       totalTicks();

    // IArchEventHandler overrides
    bool onPageFault(void* addr, u32 errorCode, u32 eip) override;
    void onException(ExceptionType type, u32 errorCode) override;
    void saveCurrentContext(void* frame) override;
    u32  onSyscall(u32 cmd, u32 p1, u32 p2, u32 p3, u32 p4, u32 p5) override;

    //Single point of truth para el cleanup del lifecycle de un Thread.
    //Nadie fuera de AdminProcess debe hacer el bloque manual cancelWait +
    //sleep + scheduler->remove + unregister + enqueueZombie — usar estos
    //helpers en su lugar para evitar duplicación y drift.
    //
    //deactivateThread: saca al thread de todas las estructuras activas
    //(wait queues, sleep, scheduler curr/ready/blocked) y lo marca ZOMBIE,
    //pero NO lo desregistra ni encola para reap. Usado por el path joinable
    //de exitCurrentThread y por cancelThread remoto — el thread queda
    //visible como ZOMBIE hasta que un joiner haga el reap.
    void deactivateThread(Thread* t);
    //terminateThread: deactivateThread + unregister + enqueueZombie.
    //Camino completo para muerte fire-and-forget (detached path,
    //killCurrentProcess, deleteProcess).
    void terminateThread(Thread* t);

    //Getters de estado interno para uso de los Services durante initialize().
    ThreadManager*   getThreadManager()  { return &threads; }
    ProcessManager*  getProcessManager() { return &processes; }
    MessageQueueIpc* getIpcQueue()       { return &ipc; }
    IWaitManager*    getWaitManager()    { return waitManager; }
    ISleepManager*   getSleepManager()   { return sleepManager; }
    IScheduler*      getScheduler()      { return scheduler; }

private:
    ThreadManager    threads;
    ProcessManager   processes;
    MessageQueueIpc  ipc;
    IWaitManager*    waitManager;
    ISleepManager*   sleepManager;
    ISchedulerPolicy* policy;
    IScheduler*       scheduler;
    Process*          kernelProcess;   //singleton para todos los kernel tasks

    void deleteProcess(Process* p);
};

#endif
