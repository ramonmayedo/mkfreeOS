#ifndef THREADMANAGER_H
#define THREADMANAGER_H
#include "../../libs/collections/LockedList.h"
#include "Thread.h"

//Directorio + ciclo de vida logico de threads.
//No conoce al scheduler — la coordinacion con ready/blocked la hace
//AdminProcess componiendo threadManager + scheduler.
class ThreadManager {
public:
    void     initialize();

    int      registerThread(Thread* t);   //asigna tid, add a allThreads, retorna tid
    void     unregisterThread(Thread* t);
    Thread* getByTid(int tid);
    bool     contains(Thread* t);

    int      count();
    Thread* getItem(int i);

    void     enqueueZombie(Thread* t);    //t->terminate() + push a zombieThreads
    //Reap solo los zombies con `deathCpu == cpuId` — los demás quedan para
    //su CPU dueño. Evita race cross-CPU en free de kernel stacks (TLB stale).
    void     reapZombies(int cpuId);

private:
    //LockedList<T> protege con SpinlockIrq. allThreads/zombieThreads son
    //accedidos desde syscalls, IRQ handlers y desde contextSwitch — el lock
    //deshabilita IRQ locales durante cada operacion.
    LockedList<Thread*> allThreads;
    LockedList<Thread*> zombieThreads;
    //Contador atomico de tid: fetchAdd garantiza unicidad entre CPUs.
    volatile u32         tid;
};

#endif
