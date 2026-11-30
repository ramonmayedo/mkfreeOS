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

#ifndef I_CLOCK_H
#define I_CLOCK_H

#include "../../defines/types.h"

//Servicio kernel-neutral de tiempo. Provee tick counter monotonico +
//RTC-based wallclock + polling timeout helper. Los consumidores (drivers,
//scheduler, FS) obtienen `IClock*` sin conocer HW ni globals de arch.
class IClock {
public:
    virtual ~IClock() {}

    //Ticks monotonicos desde arranque del kernel.
    virtual u64 getTicks() const = 0;

    //Frecuencia del timer del sistema (ticks/s).
    virtual u32 getTicksPerSecond() const = 0;

    //Tiempo absoluto (segundos RTC * TPS + sub-second ticks).
    virtual u32 getTimeU32() const = 0;

    //True si (now - startTick) >= timeoutTicks. Uso: polling con timeout.
    virtual bool expired(u64 startTick, u64 timeoutTicks) const = 0;
};

#endif
