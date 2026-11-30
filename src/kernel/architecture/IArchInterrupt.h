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

#ifndef IARCHINTERRUPT_H
#define IARCHINTERRUPT_H

#include "../defines/types.h"
#include "IrqLines.h"

struct InterruptHandler {
    void (*fn)(void *ctx, IrqLine irq);
    void *ctx;
};

//Estado de IF preservado por saveDisable — opaco al caller (u32 = EFLAGS en x86).
//Permite anidamiento seguro: restore() NO prende IRQs si el caller ya entraba
//con IF=0. Cierra los bugs historicos de sti unconditional en SpinlockIrq::unlock
//que causaron triple-fault en boot early (Malloc, IdeAtaProtocol, BitmapPageAllocator,
//DeviceManager pre-Fase 2.6a).
struct InterruptState { u32 raw; };

class IArchInterrupt {
public:
    virtual void initialize() = 0;
    //Hard set: sti/cli raw. Usar cuando SI queremos forzar el estado
    //(bootstrap, IntHandler::initialized post-IDT).
    virtual void enable()  = 0;
    virtual void disable() = 0;
    //Save/restore: preserva IF previo. Uso natural en SpinlockIrq/Mutex.
    virtual InterruptState saveDisable() = 0;
    virtual void restore(InterruptState state) = 0;
    virtual void registerHandler(IrqLine irq, void (*fn)(void *ctx, IrqLine irq), void *ctx) = 0;
    virtual void endOfInterrupt(IrqLine irq) = 0;
    virtual ~IArchInterrupt() {}
};

#endif
