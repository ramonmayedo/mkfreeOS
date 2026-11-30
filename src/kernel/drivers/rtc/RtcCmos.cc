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

#include "RtcCmos.h"
#include "../../contracts/devices/deviceids.h"
#include "../../architecture/arch.h"

#define CK_BASE_REGISTER    0x70
#define CK_CONTROL_REGISTER 0x71

extern Arch arch;

RtcCmos::RtcCmos() {}

void* RtcCmos::queryInterface(u32 iid) {
    if (iid == IID_RTC)           return static_cast<IRtcDevice*>(this);
    if (iid == IID_DEVICE_EXPORT) return static_cast<IDeviceExport*>(this);
    return 0;
}

void RtcCmos::getTime(u32* ahour, u32* aminute, u32* asecond) {
    u32 dataHour, dataMinute, dataSecond;
    arch.io->write8(CK_BASE_REGISTER, 0x95);

    arch.io->write8(CK_BASE_REGISTER, 4);
    dataHour = arch.io->read8(CK_CONTROL_REGISTER);
    *ahour = dataHour - ((u32) dataHour / 16) * 6;

    arch.io->write8(CK_BASE_REGISTER, 2);
    dataMinute = arch.io->read8(CK_CONTROL_REGISTER);
    *aminute = dataMinute - ((u32) dataMinute / 16) * 6;

    arch.io->write8(CK_BASE_REGISTER, 0);
    dataSecond = arch.io->read8(CK_CONTROL_REGISTER);
    *asecond = dataSecond - ((u32) dataSecond / 16) * 6;
}

void RtcCmos::getDate(u32* ayear, u32* amonth, u32* aday) {
    u32 dataYear, dataMonth, dataDay;
    arch.io->write8(CK_BASE_REGISTER, 0x95);

    arch.io->write8(CK_BASE_REGISTER, 9);
    dataYear = arch.io->read8(CK_CONTROL_REGISTER);
    *ayear = dataYear - ((u32) dataYear / 16) * 6;

    arch.io->write8(CK_BASE_REGISTER, 8);
    dataMonth = arch.io->read8(CK_CONTROL_REGISTER);
    *amonth = dataMonth - ((u32) dataMonth / 16) * 6;

    arch.io->write8(CK_BASE_REGISTER, 7);
    dataDay = arch.io->read8(CK_CONTROL_REGISTER);
    *aday = dataDay - ((u32) dataDay / 16) * 6;
}

void RtcCmos::getWeekDay(u32* aweekDay) {
    u32 dataWeekday;
    arch.io->write8(CK_BASE_REGISTER, 0x95);
    arch.io->write8(CK_BASE_REGISTER, 6);
    dataWeekday = arch.io->read8(CK_CONTROL_REGISTER);
    if (dataWeekday < 6) *aweekDay = dataWeekday + 2;
    else *aweekDay = dataWeekday - 5;
}

void RtcCmos::getSnapshot(ClockMap& out) {
    getTime(&out.hour,  &out.minute, &out.second);
    getDate(&out.year,  &out.month,  &out.day);
    getWeekDay(&out.weekDay);
    out.weakUp = 0;
}
