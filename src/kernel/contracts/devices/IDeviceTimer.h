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

#ifndef I_DEVICE_TIMER_H
#define I_DEVICE_TIMER_H

#include "../../defines/types.h"

//Servicio de timer expuesto a device drivers. Interface narrow para polling
//con timeout: los drivers reciben esto via ctor/init injection sin conocer
//la impl concreta (Clock en core/time/). Paralelo a ITimeProvider (que
//devuelve wallclock a los filesystem drivers).
class IDeviceTimer {
public:
    virtual ~IDeviceTimer() {}

    //Ticks monotonicos desde arranque del kernel.
    virtual u64 getTicks() const = 0;

    //True si (now - startTick) >= timeoutTicks. Uso: polling con timeout.
    virtual bool expired(u64 startTick, u64 timeoutTicks) const = 0;
};

#endif
