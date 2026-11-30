#ifndef SCHEDULER_H
#define SCHEDULER_H

#include "IScheduler.h"
#include "ISchedulerPolicy.h"
#include "../../libs/collections/IntrusiveList.h"
#include "../sync/PerCpu.h"
#include "../sync/Spinlock.h"   //SpinlockIrq — para _addLock
#include "../process/Thread.h"

//Impl generico: ready + blocked como LockedIntrusiveList<Thread> (intrusive
//via `Thread::schedNode`, cero heap ops per push/remove, SpinlockIrq interno
//para safety con IRQ context). El algoritmo lo pone la policy.
//NO owns policy — AdminProcess la crea y destruye.
class Scheduler : public IScheduler {
public:
    Scheduler(ISchedulerPolicy* apolicy);
    ~Scheduler();

    void     initialize() override;

    void     add(Thread*) override;
    void     remove(Thread*) override;
    void     wakeup(Thread*, int prio) override;
    void     removeBlocked(Thread*) override;
    void     blockCurrent(u32 reason) override;
    Thread* current() override;
    void     deactivateCurrent() override;
    Thread* pickNext() override;
    void     activate(Thread*) override;
    bool     tick() override;
    bool     hasRunnable() override;
    void     disablePreemption() override;
    void     enablePreemption()  override;
    bool     isPreemptionDisabled() const override;

private:
    //Fase 3a-2b v2: runqueue per-CPU. Cada CPU sólo hace pickNext de SU
    //ready local. Wrapper con default ctor requerido por `PerCpu<T>` — la
    //lista intrusiva necesita el NodeMember en construccion.
    struct ReadyQueue {
        LockedIntrusiveList<Thread> list;
        ReadyQueue() : list(&Thread::schedNode) {}
    };
    PerCpu<ReadyQueue>          ready;
    //blocked es GLOBAL — cross-CPU wakeups (IPC/wait/socket) son comunes y
    //un thread bloqueado no compite por CPU, asi que centralizarlo simplifica.
    //El thread despierto vuelve al ready de SU cpuId original.
    LockedIntrusiveList<Thread> blocked;
    //curr per-CPU (Fase 3a-2a). Cada CPU escribe su propio slot sin race.
    PerCpu<Thread*>    curr;
    ISchedulerPolicy*  policy;       // non-owning
    int                _preemptCount;  // 0 = preemptible
    //Fase 3a-2b v2: round-robin assignment de threads nuevos a CPUs en add().
    //Sin migration; cada thread se pega a su cpu de nacimiento.
    u32                nextCpuAssign;
    //Fase 4c: serializa la RMW de nextCpuAssign entre CPUs concurrentes.
    //Sin esto, dos add() paralelos podian leer el mismo valor y romper
    //round-robin (colision de cpuId — no corrupcion de listas, pero
    //desbalance de load).
    SpinlockIrq        _addLock;
};

#endif
