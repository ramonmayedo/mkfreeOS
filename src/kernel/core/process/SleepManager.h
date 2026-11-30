#ifndef SLEEPMANAGER_H
#define SLEEPMANAGER_H
#include "ISleepManager.h"
#include "../../libs/collections/IntrusiveList.h"
#include "Thread.h"

class SleepManager : public ISleepManager {
public:
    SleepManager();
    void initialize() override;

    void addSleeper(Thread* t, u32 wakeupTick) override;
    bool dequeueExpired(u32 now, Thread** outThread) override;
    bool isSleeping(Thread* t) override;
    void cancelSleep(Thread* t) override;
    void removeThread(Thread* t) override;

private:
    //Lista intrusiva de threads dormidos. Node embebido (Thread::sleepNode)
    //hace push/remove O(1) sin heap. `Thread::wakeupTick` guarda el tick
    //de expiración — sin necesidad de struct wrapper (antes: Ssleeper).
    //Cada op bajo SpinlockIrq — safe callable desde IRQ context.
    LockedIntrusiveList<Thread> sleepers;
};

#endif
