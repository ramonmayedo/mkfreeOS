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

#ifndef INTERRUPTMANAGER_H
#define INTERRUPTMANAGER_H
#include "../../contracts/managers/IInterruptManagerPublic.h"

//Fachada neutral que expone el subsistema de interrupciones al kernel/drivers.
//Delega en arch.interrupt (la implementacion de la arquitectura activa) para
//que ningun consumidor de core dependa directamente de la interfaz arch.
class InterruptManager : public IInterruptManagerPublic {
public:
    InterruptManager();
    void initialize();
    void enable();
    void disable();
    //IInterruptManagerPublic — API neutral (IrqLine) para drivers
    void registerHandler(IrqLine irq, void (*fn)(void *ctx, IrqLine irq), void *ctx) override;
    void endOfInterrupt(IrqLine irq)                                                  override;
};

#endif
