#include "X86Atomic.h"

//Traducción MemoryOrder → __ATOMIC_* de GCC. Aísla el detalle del compilador
//en el backend; el contrato IArchAtomic queda libre de esa dependencia.
static int toGccMemoryOrder(MemoryOrder order) {
    switch (order) {
        case moRelaxed: return __ATOMIC_RELAXED;
        case moAcquire: return __ATOMIC_ACQUIRE;
        case moRelease: return __ATOMIC_RELEASE;
        case moAcqRel:  return __ATOMIC_ACQ_REL;
        case moSeqCst:  return __ATOMIC_SEQ_CST;
    }
    return __ATOMIC_SEQ_CST;   //defensive default
}

//---- SMP-first: ordering explícito -----------------------------------------

u32 X86Atomic::load(const volatile u32* addr, MemoryOrder order) {
    return __atomic_load_n(addr, toGccMemoryOrder(order));
}

void X86Atomic::store(volatile u32* addr, u32 val, MemoryOrder order) {
    __atomic_store_n(addr, val, toGccMemoryOrder(order));
}

u32 X86Atomic::exchange(volatile u32* addr, u32 val, MemoryOrder order) {
    return __atomic_exchange_n(addr, val, toGccMemoryOrder(order));
}

bool X86Atomic::cmpxchg(volatile u32* addr, u32* expected, u32 desired,
                        MemoryOrder success, MemoryOrder failure) {
    return __atomic_compare_exchange_n(addr, expected, desired,
                                        /*weak=*/false,
                                        toGccMemoryOrder(success),
                                        toGccMemoryOrder(failure));
}

u32 X86Atomic::fetchAddOrdered(volatile u32* addr, u32 delta, MemoryOrder order) {
    return __atomic_fetch_add(addr, delta, toGccMemoryOrder(order));
}

u32 X86Atomic::fetchSubOrdered(volatile u32* addr, u32 delta, MemoryOrder order) {
    return __atomic_fetch_sub(addr, delta, toGccMemoryOrder(order));
}

//---- Legacy: convenience wrappers ------------------------------------------
//testAndSet acquire, release release, resto seqCst. El compilador inlinea
//estos wrappers — coste cero en runtime.

u32 X86Atomic::testAndSet(volatile u32* addr, u32 val) {
    return exchange(addr, val, moAcquire);
}

void X86Atomic::release(volatile u32* addr) {
    store(addr, 0, moRelease);
}

bool X86Atomic::compareExchange(volatile u32* addr, u32 expected, u32 desired) {
    u32 exp = expected;
    return cmpxchg(addr, &exp, desired, moSeqCst, moSeqCst);
}

u32 X86Atomic::fetchAdd(volatile u32* addr, u32 delta) {
    return fetchAddOrdered(addr, delta, moSeqCst);
}

u32 X86Atomic::fetchSub(volatile u32* addr, u32 delta) {
    return fetchSubOrdered(addr, delta, moSeqCst);
}

//PAUSE — reduce contention SMT en spin loops.
void X86Atomic::relax() {
    asm volatile ("pause" ::: "memory");
}

//Memory barriers. x86-TSO no reordena load→load ni store→store; acquire y
//release sólo necesitan bloquear el reordenamiento del compilador. mfence
//sólo hace falta para bloquear store→load (barrera total).
void X86Atomic::barrierAcquire() { asm volatile (""       ::: "memory"); }
void X86Atomic::barrierRelease() { asm volatile (""       ::: "memory"); }
void X86Atomic::barrierFull()    { asm volatile ("mfence" ::: "memory"); }
