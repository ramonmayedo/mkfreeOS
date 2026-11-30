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

#include "InterruptManager.h"
#include "../../architecture/arch.h"

extern Arch arch;

InterruptManager::InterruptManager() {}

//Delegacion 1-linea a arch.interrupt (la implementacion concreta la enlaza archBootstrap()).
void InterruptManager::initialize()   { arch.interrupt->initialize(); }
void InterruptManager::enable()       { arch.interrupt->enable(); }
void InterruptManager::disable()      { arch.interrupt->disable(); }
void InterruptManager::registerHandler(IrqLine irq, void (*fn)(void *ctx, IrqLine irq), void *ctx) { arch.interrupt->registerHandler(irq, fn, ctx); }
void InterruptManager::endOfInterrupt(IrqLine irq) { arch.interrupt->endOfInterrupt(irq); }
