#ifndef IARCHATOMIC_H
#define IARCHATOMIC_H
#include "../defines/types.h"

//Memory ordering explícito — semántica al estilo C11/C++11:
//  moRelaxed: sin ordering (sólo atomicidad — contadores estadísticos).
//  moAcquire: loads posteriores no se re-ordenan antes — usado en lock().
//  moRelease: stores anteriores se completan antes — usado en unlock().
//  moAcqRel:  ambos — usado en RMW que produce cambio observable.
//  moSeqCst:  ordering total entre CPUs — seguro pero costoso (default legacy).
//
//El contrato es semántico; cada backend elige cómo traducirlo a instrucciones
//nativas y builtins del compilador.
enum MemoryOrder {
    moRelaxed,
    moAcquire,
    moRelease,
    moAcqRel,
    moSeqCst
};

//Primitivas atómicas del arch. Core las usa vía arch.atomic sin conocer el
//mecanismo subyacente (LOCK+XCHG en x86, LL/SC en ARM, __atomic_* builtins).
class IArchAtomic {
public:
    virtual ~IArchAtomic() {}

    //---- Legacy: convenience wrappers sobre la API explícita ----------------
    //testAndSet acquire, release release, resto seqCst. Nuevo código debería
    //usar la API explícita; estos se mantienen por callers existentes.

    //Escribe `val` en *addr y retorna el valor anterior — semántica acquire:
    //si retorna 0 (lock adquirido), los loads posteriores ven los stores del
    //owner anterior a su release. Wrapper sobre exchange(..., moAcquire).
    virtual u32  testAndSet(volatile u32* addr, u32 val) = 0;
    //Escribe 0 en *addr con semántica release — stores anteriores visibles a
    //otros CPUs antes de que observen el 0. Wrapper sobre store(..., moRelease).
    virtual void release(volatile u32* addr) = 0;
    //Hint al CPU: "estoy en un spin loop" — reduce contention SMT (PAUSE en x86).
    virtual void relax() = 0;

    //CAS atómico seqCst: si *addr == expected, escribe desired y retorna true.
    //Wrapper sobre cmpxchg con moSeqCst en success/failure.
    virtual bool compareExchange(volatile u32* addr, u32 expected, u32 desired) = 0;
    //Atomic add seqCst: *addr += delta. Retorna el valor ANTERIOR a la suma.
    //Wrapper sobre fetchAddOrdered(..., moSeqCst).
    virtual u32  fetchAdd(volatile u32* addr, u32 delta) = 0;
    //Atomic sub seqCst: *addr -= delta. Retorna el valor ANTERIOR.
    //Wrapper sobre fetchSubOrdered(..., moSeqCst).
    virtual u32  fetchSub(volatile u32* addr, u32 delta) = 0;

    //Memory barriers explícitas — expresan semántica ordenada, el backend
    //decide la instrucción (compiler barrier en x86-TSO, dmb ish en ARM, etc.).
    //Reservadas para lock-free code que no encaja en CAS/xchg/load/store.
    virtual void barrierAcquire() = 0;
    virtual void barrierRelease() = 0;
    virtual void barrierFull()    = 0;

    //---- SMP-first: ordering explícito --------------------------------------

    //Load atómico. Usar moAcquire para leer un flag y observar los stores del
    //writer; moRelaxed para contadores estadísticos.
    virtual u32  load    (const volatile u32* addr, MemoryOrder order) = 0;
    //Store atómico. Usar moRelease para publicar cambios previos al lector;
    //moRelaxed para contadores.
    virtual void store   (volatile u32* addr, u32 val, MemoryOrder order) = 0;
    //Exchange (swap atómico). Retorna el valor anterior.
    virtual u32  exchange(volatile u32* addr, u32 val, MemoryOrder order) = 0;
    //CAS con ordering separado para success/failure. `expected` es in/out:
    //si CAS falla, escribe el valor observado ahí. Retorna true si success.
    virtual bool cmpxchg (volatile u32* addr, u32* expected, u32 desired,
                          MemoryOrder success, MemoryOrder failure) = 0;
    //RMW ordenados.
    virtual u32  fetchAddOrdered(volatile u32* addr, u32 delta, MemoryOrder order) = 0;
    virtual u32  fetchSubOrdered(volatile u32* addr, u32 delta, MemoryOrder order) = 0;
};

#endif
