#ifndef ATOMIC_H
#define ATOMIC_H
#include "../IArchAtomic.h"

//Impl común Intel de IArchAtomic. Usa builtins __atomic_* de GCC (C11-aligned) que
//emiten LOCK CMPXCHG / LOCK XADD / MFENCE etc. según el memory ordering
//solicitado. Válido tanto para x86 (32-bit) como x64 (64-bit).
class Atomic : public IArchAtomic {
public:
    //Legacy: wrappers sobre la API explícita (testAndSet acquire, release
    //release, compareExchange/fetchAdd/fetchSub seqCst).
    u32  testAndSet(volatile u32* addr, u32 val) override;
    void release(volatile u32* addr) override;
    void relax() override;
    bool compareExchange(volatile u32* addr, u32 expected, u32 desired) override;
    u32  fetchAdd(volatile u32* addr, u32 delta) override;
    u32  fetchSub(volatile u32* addr, u32 delta) override;
    void barrierAcquire() override;
    void barrierRelease() override;
    void barrierFull()    override;

    //SMP-first: ordering explícito
    u32  load    (const volatile u32* addr, MemoryOrder order) override;
    void store   (volatile u32* addr, u32 val, MemoryOrder order) override;
    u32  exchange(volatile u32* addr, u32 val, MemoryOrder order) override;
    bool cmpxchg (volatile u32* addr, u32* expected, u32 desired,
                  MemoryOrder success, MemoryOrder failure) override;
    u32  fetchAddOrdered(volatile u32* addr, u32 delta, MemoryOrder order) override;
    u32  fetchSubOrdered(volatile u32* addr, u32 delta, MemoryOrder order) override;
};

#endif
