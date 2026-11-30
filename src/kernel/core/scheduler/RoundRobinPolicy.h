#ifndef ROUNDROBINPOLICY_H
#define ROUNDROBINPOLICY_H

#include "ISchedulerPolicy.h"

//Politica round-robin con quantum adaptativo via EMA ponderada del ultimo
//consumo (filter en [0,100]). Preserva la formula original del scheduler
//monolitico previo al refactor.
class RoundRobinPolicy : public ISchedulerPolicy {
public:
    void onCreate(Thread* t) override;
    void onActivate(Thread* t) override;
    void onDeactivate(Thread* t) override;
    bool onTick(Thread* t) override;
};

#endif
