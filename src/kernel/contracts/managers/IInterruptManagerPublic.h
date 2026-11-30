#ifndef IINTERRUPTMANAGERPUBLIC_H
#define IINTERRUPTMANAGERPUBLIC_H
#include "../../architecture/IrqLines.h"

//API "hacia fuera" del InterruptManager — lo que un driver puede invocar.
//La concreta (InterruptManager) implementa esta interfaz. Aparte, retiene
//metodos de bootstrap (initialize/enable/disable) para uso del core.
class IInterruptManagerPublic {
public:
    virtual ~IInterruptManagerPublic() {}
    //Registra un handler para el IRQ dado. `ctx` se pasa a fn en cada disparo.
    virtual void registerHandler(IrqLine irq, void (*fn)(void* ctx, IrqLine irq), void* ctx) = 0;
    //EOI al controlador (PIC/APIC) — llamar desde el handler tras servir el IRQ.
    virtual void endOfInterrupt(IrqLine irq) = 0;
};

#endif
