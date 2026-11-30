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

#include "Clock.h"
#include "../../contracts/devices/deviceids.h"
#include "../../contracts/devices/IDevice.h"
#include "../../architecture/x86/Pit8253.h"   //TICKS_PER_SECOND
#include "../../libs/math/KMath.h"             //mod64

Clock::Clock() : ticks(0), rtc(0) {}

void Clock::onTick() { ticks++; }

bool Clock::onDevice(IDevice* device, IDeviceManagerPublic* dm) {
    (void) dm;
    IRtcDevice* r = (IRtcDevice*) device->queryInterface(IID_RTC);
    if (!r) return false;
    rtc = r;
    return true;
}

u64 Clock::getTicks() const           { return ticks; }
u32 Clock::getTicksPerSecond() const  { return TICKS_PER_SECOND; }

ClockMap Clock::get() const {
    ClockMap m = {};
    if (rtc) rtc->getSnapshot(m);
    return m;
}

u32 Clock::getTimeU32() const {
    if (!rtc) return 0;
    ClockMap m;
    rtc->getSnapshot(m);
    //KMath::mod64 evita __umoddi3 (no libgcc en freestanding) sin trunc.
    u32 subTicks = (u32) KMath::mod64(ticks, TICKS_PER_SECOND);
    return ((m.hour * 60 + m.minute) * 60 + m.second) * TICKS_PER_SECOND + subTicks;
}

bool Clock::expired(u64 startTick, u64 timeoutTicks) const {
    return (ticks - startTick) >= timeoutTicks;
}

FileTimestamp Clock::now() {
    if (!rtc) return {};
    ClockMap m;
    rtc->getSnapshot(m);
    return { m.year, m.month, m.day, m.hour, m.minute, m.second };
}
