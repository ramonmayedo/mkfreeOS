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

#ifndef SCHEDULER_SERVICE_H
#define SCHEDULER_SERVICE_H

#include "IScheduler.h"

class Thread;
class ThreadManager;

//Fachada de scheduling. Encapsula la primitiva `schedule()` (deactivate +
//pickNext + activate + context switch) y el idle loop. El context switch a
//nivel arch usa arch.cpu->switchContext; reapZombies se hace desde la stack
//del thread que recien resume (nunca desde la del que muere).
class SchedulerService {
public:
    void    initialize(IScheduler* scheduler, ThreadManager* threads);
    void    schedule();
    Thread* current();
    bool    hasRunnable();
    //Fix SMP (Fase 3): acceso al IScheduler subyacente para que Mutex/Sem
    //puedan llamar pushBlocked() dentro de sus critical sections.
    IScheduler* getScheduler() { return scheduler; }

private:
    IScheduler*    scheduler;
    ThreadManager* threads;
    void contextSwitch1(Thread* prev, Thread* next);
};

#endif
