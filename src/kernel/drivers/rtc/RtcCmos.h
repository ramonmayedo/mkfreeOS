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

#ifndef RTC_CMOS_H
#define RTC_CMOS_H

#include "../../contracts/devices/IDevice.h"
#include "../../contracts/devices/IRtcDevice.h"
#include "../../contracts/devices/IDeviceExport.h"

//Driver CMOS RTC (ports 0x70/0x71). Se registra via DeviceManager pero no
//se expone en VFS (no implementa IProcessHandleProvider). El servicio Clock
//(core/time/) es el unico consumer — le llega este device via onDevice().
class RtcCmos : public IDevice, public IRtcDevice, public IDeviceExport {
public:
    RtcCmos();
    void* queryInterface(u32 iid) override;

    //IDeviceExport
    const char* getClassName() override { return "clock"; }
    const char* getName()      override { return "rtc"; }

    //IRtcDevice
    void getSnapshot(ClockMap& out) override;

private:
    void getTime(u32* h, u32* m, u32* s);
    void getDate(u32* y, u32* m, u32* d);
    void getWeekDay(u32* w);
};

#endif
