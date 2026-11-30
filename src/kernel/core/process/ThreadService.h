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

#ifndef THREAD_SERVICE_H
#define THREAD_SERVICE_H

#include "../../defines/types.h"

class Thread;
class Process;
class ThreadManager;
class IScheduler;
class IWaitManager;
class ISleepManager;
class SchedulerService;
class SyncService;

//Servicio de ciclo de vida de threads — registro + pthread lifecycle.
//Delega en ThreadManager (directorio), IScheduler (add/remove), IWaitManager
//(cleanup), ISleepManager (cleanup), SyncService (wait/notify), SchedulerService
//(schedule()).
class ThreadService {
public:
    void initialize(ThreadManager* tm, IScheduler* sched,
                    IWaitManager* wm, ISleepManager* slm,
                    SchedulerService* schedSvc, SyncService* sync);

    // Registro
    int      addThread     (Thread*);
    int      deleteThread  (int tid);
    Thread*  getThread     (int tid);
    bool     isThreadAlive (Thread*);
    int      threadCountFor(Process*);

    // pthread lifecycle
    void     killCurrentThread();                       //self-exit sin retval
    void     exitCurrentThread(void* retval);           //pthread_exit — noreturn
    bool     joinThread   (int tid, void** retval);
    bool     detachThread (int tid);
    bool     cancelThread (int tid, void* retval);
    void     yield        ();

private:
    ThreadManager*   threads;
    IScheduler*      scheduler;
    IWaitManager*    waitManager;
    ISleepManager*   sleepManager;
    SchedulerService* schedSvc;
    SyncService*     sync;
};

#endif
