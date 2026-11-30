#ifndef IRQLINES_H
#define IRQLINES_H

//IRQ lines neutrales — cada arch mapea a su vector físico internamente.
//Drivers/core usan estos nombres; NO conocen X86_IRQ_* ni valores físicos.
//Si otra architectura tiene una línea que no encaja, agrega su propio mapper
//interno (vector físico ↔ IrqLine) en su impl de IArchInterrupt.
enum IrqLine {
    IRQ_PIT_TIMER  = 0,
    IRQ_KEYBOARD   = 1,
    IRQ_MOUSE      = 2,
    IRQ_DISK_0     = 3,
    IRQ_DISK_1     = 4,
    IRQ_FPU_ERROR  = 5,
    IRQ_APIC_TIMER = 6,
    IRQ_COUNT      = 7,
};

#endif
