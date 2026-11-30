#include "SleepManager.h"

//`sleepers` se construye con NodeMember apuntando al `sleepNode` de Thread.
//`Ssleeper` struct ya no existe — el wakeupTick vive en Thread::wakeupTick.
SleepManager::SleepManager() : sleepers(&Thread::sleepNode) {}

void SleepManager::initialize() {
    //LockedIntrusiveList se auto-inicializa. Mantenido por compat con ISleepManager.
}

void SleepManager::addSleeper(Thread* t, u32 wakeupTick) {
    if (t->sleepNode.linked()) return;   //idempotente
    t->wakeupTick = wakeupTick;
    sleepers.pushBack(t);
}

bool SleepManager::dequeueExpired(u32 now, Thread** outThread) {
    //Walk bajo lock manual (batch). Devuelve el primer expirado y desenlaza.
    sleepers.lock();
    IntrusiveList<Thread> &snap = sleepers.unlocked();
    for (Thread* t = snap.front(); t != 0; t = snap.next(t)) {
        if (now >= t->wakeupTick) {
            snap.remove(t);
            sleepers.unlock();
            *outThread = t;
            return true;
        }
    }
    sleepers.unlock();
    return false;
}

bool SleepManager::isSleeping(Thread* t) {
    //Sin walk: chequeo O(1) via el `_linked` bool del node.
    return t->sleepNode.linked();
}

//Semanticamente distinto de removeThread — hoy comparten impl.
//cancelSleep = el thread interrumpe su sleep (senal); removeThread = el thread muere.
void SleepManager::cancelSleep(Thread* t) {
    removeThread(t);
}

void SleepManager::removeThread(Thread* t) {
    if (!t->sleepNode.linked()) return;
    sleepers.remove(t);   //O(1) unlink, atómico bajo lock interno
}
