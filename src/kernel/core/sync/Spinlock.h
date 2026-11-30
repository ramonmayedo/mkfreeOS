#ifndef SPINLOCK_H
#define SPINLOCK_H
#include "../../defines/types.h"

//Spinlock — busy-wait lock para exclusion mutua entre CPUs. Delega la
//operacion atomica a arch.atomic (core no conoce asm).
//NO deshabilita interrupciones — si el dato tambien se accede desde un IRQ
//handler del mismo CPU, usar SpinlockIrq o cli/sti manual alrededor.
class Spinlock {
public:
    Spinlock();
    void lock();
    bool tryLock();   //retorna true si consiguio el lock, false si estaba tomado
    void unlock();

    //Un lock no tiene semantica de valor: copiarlo produciria dos locks
    //fisicamente distintos con estado divergente. Prohibido.
    Spinlock(const Spinlock&)            = delete;
    Spinlock& operator=(const Spinlock&) = delete;
    Spinlock(Spinlock&&)                 = delete;
    Spinlock& operator=(Spinlock&&)      = delete;
private:
    volatile u32 flag;   //0 = libre, 1 = tomado
};

//Spinlock + save/restore de IF — protege datos compartidos entre CPUs Y
//accedidos desde IRQ handlers del CPU local. `unlock()` **preserva** el
//estado de IF que tenia el caller al hacer lock() (via IArchInterrupt::
//saveDisable/restore). Anidamiento seguro; no dispara sti prematuro en
//boot pre-IDT (Fase 2.6a).
//
//PRECONDICION: `savedState` es el RFLAGS.IF del CPU que llamo a lock().
//El MISMO CPU debe llamar a unlock() — restaurar ese estado en otro CPU
//corromperia el estado de IRQs. El patron habitual lock()/critical
//section/unlock() dentro de la misma funcion lo garantiza; handoffs
//cross-CPU del lock son BUG DE USO.
#include "../../architecture/IArchInterrupt.h"

class SpinlockIrq {
public:
    SpinlockIrq();
    void lock();
    bool tryLock();
    void unlock();

    SpinlockIrq(const SpinlockIrq&)            = delete;
    SpinlockIrq& operator=(const SpinlockIrq&) = delete;
    SpinlockIrq(SpinlockIrq&&)                 = delete;
    SpinlockIrq& operator=(SpinlockIrq&&)      = delete;
private:
    Spinlock       inner;
    InterruptState savedState;   //solo el owner del inner lee/escribe.
};

#endif
