#include "WaitManager.h"

//`waiters` se construye con NodeMember apuntando al campo `waitNode` de Thread.
//Todas las operaciones del ring de espera pasan por ahí — cero heap ops.
WaitManager::WaitManager() : waiters(&Thread::waitNode) {}

void WaitManager::initialize() {
    //LockedIntrusiveList se auto-inicializa (fields con defaults).
    //Método mantenido por compat con IWaitManager::initialize().
}

void WaitManager::registerWait(Thread* t, WaitReason reason, u32 object) {
    //Idempotente: si ya está registrado, no duplicar. `linked()` es O(1) —
    //chequea que waitNode.next != 0 || prev != 0.
    if (t->waitNode.linked()) return;
    t->waitReason = (u32) reason;
    t->waitObject = object;
    waiters.pushBack(t);   //atómico bajo SpinlockIrq interno del LockedIntrusiveList
}

bool WaitManager::dequeueWaiter(WaitReason reason, u32 object, Thread** outThread) {
    //Walk bajo lock manual (batch, evita lock/unlock por cada acceso).
    //Iteración O(n) con front/next — sin O(n²) del getItem por índice.
    waiters.lock();
    IntrusiveList<Thread> &snap = waiters.unlocked();
    for (Thread* t = snap.front(); t != 0; t = snap.next(t)) {
        if (t->waitReason == (u32) reason && t->waitObject == object) {
            snap.remove(t);   //unlink O(1) — sin heap
            waiters.unlock();
            *outThread = t;
            return true;
        }
    }
    waiters.unlock();
    return false;
}

bool WaitManager::isWaiting(Thread* t) {
    //Sin walk: `linked()` chequea si el nodo está enlazado. O(1).
    return t->waitNode.linked();
}

//Semantica separada de removeThread — hoy comparten impl.
//cancelWait = el thread cambio de condicion; removeThread = el thread muere.
//Mantener separado documenta intent para callers y permite divergir despues.
void WaitManager::cancelWait(Thread* t) {
    removeThread(t);
}

void WaitManager::removeThread(Thread* t) {
    if (!t->waitNode.linked()) return;
    waiters.remove(t);   //O(1), atómico bajo lock interno
}
