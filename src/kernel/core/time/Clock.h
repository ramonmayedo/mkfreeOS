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

#ifndef CLOCK_H
#define CLOCK_H

#include "IClock.h"
#include "../../contracts/managers/IDeviceSubscriber.h"

class IDeviceManagerPublic;

#include "../../contracts/devices/IRtcDevice.h"
#include "../../contracts/devices/IDeviceTimer.h"
#include "../../contracts/filesystem/ITimeProvider.h"
#include "../../defines/TimeType.h"

//Impl Clock: owns tick counter monotonico + subscribes al DeviceManager para
//recibir IRtcDevice (RtcCmos driver). onTick() lo llama el timer IRQ callback
//(AdminProcess). getTimeU32() combina RTC snapshot + ticks para precision ms.
//Multi-implements por contexto de consumo:
//  IClock         → API interna de core (rich: ticks + TPS + wallclock + expired)
//  ITimeProvider  → FS drivers (via IKernelServices, para file timestamps)
//  IDeviceTimer   → device drivers (via ctor/init injection, para polling+timeout)
class Clock : public IClock,
              public IDeviceSubscriber,
              public ITimeProvider,
              public IDeviceTimer {
public:
    Clock();

    //Incremento del tick counter. Llamado desde el timer IRQ callback.
    void onTick();

    //Snapshot completo RTC — usado por KernelServices para FS timestamps.
    ClockMap get() const;

    //IDeviceSubscriber
    bool onDevice(IDevice* device, IDeviceManagerPublic* dm) override;

    //IClock overrides
    u64  getTicks() const override;
    u32  getTicksPerSecond() const override;
    u32  getTimeU32() const override;
    bool expired(u64 startTick, u64 timeoutTicks) const override;

    //ITimeProvider override
    FileTimestamp now() override;

private:
    volatile u64 ticks;      //monotonic, incrementado por onTick()
    IRtcDevice*  rtc;        //injectado via onDevice() cuando llega RTC device
};

#endif
