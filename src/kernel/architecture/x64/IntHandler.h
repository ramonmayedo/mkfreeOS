#ifndef INTHANDLER64_H
#define INTHANDLER64_H

#include "../IArchInterrupt.h"
#include "../intel/Ioapic.h"
#include "../intel/Pic8259.h"
#include "Lapic.h"

enum InterruptControllerMode {
    ControllerPic8259, ControllerIoApic
};

class IntHandler : public IArchInterrupt {
public:
    IntHandler();
    void initialized();
    int  enabledInterrupt(u8 index, u64 handler);
    void eoi();
    bool initializedCPUs(Cpus *cpu);
    int  getLapicId();
    void initializeApLapic();
    void sendReschedIpi(u32 targetLapicId);
    //IArchInterrupt
    void initialize() override;
    void enable() override;
    void disable() override;
    InterruptState saveDisable() override;
    void           restore(InterruptState state) override;
    void registerHandler(IrqLine irq, void (*fn)(void *ctx, IrqLine irq), void *ctx) override;
    void endOfInterrupt(IrqLine irq) override;
    void dispatch(int vector);
private:
    InterruptControllerMode controllerMode;
    Pic8259 pic8259;
    Ioapic  ioapic;
    Lapic   lapic;
    InterruptHandler handlers[IRQ_COUNT];
};

#endif
