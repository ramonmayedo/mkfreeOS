/*Copyright (C) 2019  Ramón Mayedo Morales (mkfreeos@gmail.com)

This program is free software: you can redistribute it and/or modify
it under the terms of the GNU General Public License as published by
the Free Software Foundation, either version 3 of the License, or
(at your option) any later version.

This program is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU General Public License for more details.

You should have received a copy of the GNU General Public License
along with this program.  If not, see <http://www.gnu.org/licenses/>
 */

#ifndef INTHANDLER_H
#define INTHANDLER_H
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
    //Legacy — sin tocar (compat con call-sites existentes)
    void initialized();
    int enabledInterrupt(u8 index, u32 handler);
    void eoi();
    bool initializedCPUs(Cpus *cpu);
    int getLapicId();
    //Fase 3a-2b: init del LAPIC local del AP. Passthrough a lapic.initializeAp()
    //— evita exponer el campo lapic a IntFunction.cc/c_bootCpus.
    void initializeApLapic();
    //Fase 3a-3: dispara IPI de reschedule al target LAPIC. Passthrough a lapic.sendIpi
    //con vector X86_IRQ_RESCHED_IPI. Usado por X86Cpu::sendReschedIpi.
    void sendReschedIpi(u32 targetLapicId);
    //IArchInterrupt — API neutral (IrqLine); internamente mapea a vector físico x86.
    void initialize() override;
    void enable() override;
    void disable() override;
    InterruptState saveDisable() override;
    void           restore(InterruptState state) override;
    void registerHandler(IrqLine irq, void (*fn)(void *ctx, IrqLine irq), void *ctx) override;
    void endOfInterrupt(IrqLine irq) override;
    //dispatch(int vector) — llamado desde asm stubs (IntFunction.cc) con vector físico.
    //NO forma parte del contrato IArchInterrupt (arch-interno).
    void dispatch(int vector);
private:
    InterruptControllerMode controllerMode;
    Pic8259 pic8259;
    Ioapic ioapic;
    Lapic lapic;
    InterruptHandler handlers[IRQ_COUNT];   //storage indexado por IrqLine
};

#endif
