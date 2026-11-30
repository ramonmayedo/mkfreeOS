#ifndef IMUTEX_H
#define IMUTEX_H

//Contrato de exclusion mutua. Impls tipicas: Mutex (IRQ-disable + wait queue),
//futuros: CSpinlock (SMP), CRwMutex, etc.
//lock() bloquea al thread actual si el mutex esta tomado; retorna con el lock.
//unlock() libera; si hay threads esperando, pasa la propiedad al primero.
//tryLock() no bloquea: true si adquirio, false si estaba tomado.
class IMutex {
public:
    virtual ~IMutex() {}
    virtual void lock()    = 0;
    virtual void unlock()  = 0;
    virtual bool tryLock() = 0;
};

#endif
