#ifndef WAITMANAGER_H
#define WAITMANAGER_H
#include "IWaitManager.h"
#include "../../libs/collections/IntrusiveList.h"
#include "Thread.h"

class WaitManager : public IWaitManager {
public:
    WaitManager();
    void initialize() override;

    void registerWait(Thread* t, WaitReason reason, u32 object) override;
    bool dequeueWaiter(WaitReason reason, u32 object, Thread** outThread) override;
    bool isWaiting(Thread* t) override;
    void cancelWait(Thread* t) override;
    void removeThread(Thread* t) override;

private:
    //Lista intrusiva de threads esperando. Node embebido (Thread::waitNode)
    //hace push/remove O(1) sin heap alloc. Cada op bajo SpinlockIrq — safe
    //callable desde IRQ context (path de notify).
    //
    //Reason/object viven en Thread (Thread::waitReason/waitObject) — cero
    //struct wrapper (antes: struct Swaiter con new/delete por wait).
    LockedIntrusiveList<Thread> waiters;
};

#endif
