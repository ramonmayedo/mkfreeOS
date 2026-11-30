#include "Spinlock.h"
#include "../../architecture/arch.h"

extern Arch arch;

Spinlock::Spinlock() : flag(0) {}

void Spinlock::lock() {
    while (arch.atomic->exchange(&flag, 1, moAcquire) != 0) {
        //Spin sin re-atomizar hasta ver el flag libre — evita tráfico de
        //cache-coherence. Relaxed: la sincronización real la establece el
        //exchange/acquire de arriba cuando conseguimos el swap.
        while (arch.atomic->load(&flag, moRelaxed))
            arch.atomic->relax();
    }
}

bool Spinlock::tryLock() {
    return arch.atomic->exchange(&flag, 1, moAcquire) == 0;
}

void Spinlock::unlock() {
    arch.atomic->store(&flag, 0, moRelease);
}

SpinlockIrq::SpinlockIrq() { savedState.raw = 0; }

void SpinlockIrq::lock() {
    InterruptState s = arch.interrupt->saveDisable();
    inner.lock();
    savedState = s;   //escritura bajo lock — somos owner, sin race.
}

bool SpinlockIrq::tryLock() {
    InterruptState s = arch.interrupt->saveDisable();
    if (inner.tryLock()) { savedState = s; return true; }
    arch.interrupt->restore(s);
    return false;
}

void SpinlockIrq::unlock() {
    InterruptState s = savedState;   //snapshot antes de soltar
    inner.unlock();
    arch.interrupt->restore(s);
}
