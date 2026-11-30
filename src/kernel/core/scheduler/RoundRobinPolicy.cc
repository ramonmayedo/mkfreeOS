#include "RoundRobinPolicy.h"
#include "../process/Thread.h"
#include "../process/Process.h"

void RoundRobinPolicy::onCreate(Thread* t) {
    t->controlTime.filter             = 0;
    t->controlTime.plannedTime        = t->process->priority;
    t->controlTime.standarTime        = t->process->priority;
    t->controlTime.beforeConsumedTime = t->process->priority;
    t->controlTime.timeConsumed       = 0;
}

//Recomputa el quantum via EMA ponderada:
//   plannedTime = filter*consumedReciente + (100-filter)*standarTime
//Cuanto mas alto el filter (thread bursty por I/O), mas peso al consumo real.
void RoundRobinPolicy::onActivate(Thread* t) {
    t->controlTime.timeConsumed += t->controlTime.beforeConsumedTime;
    t->controlTime.plannedTime = (
        t->controlTime.filter * t->controlTime.beforeConsumedTime +
        (100 - t->controlTime.filter) * t->controlTime.standarTime
    ) / 100;
    t->controlTime.beforeConsumedTime = 0;
}

void RoundRobinPolicy::onDeactivate(Thread* t) {
    (void) t;   //Sin bookkeeping de salida hoy — hook reservado.
}

//Consume 1 tick del quantum. Preempt cuando se agota.
bool RoundRobinPolicy::onTick(Thread* t) {
    t->controlTime.beforeConsumedTime++;
    return t->controlTime.beforeConsumedTime >= (u32) t->controlTime.plannedTime;
}
