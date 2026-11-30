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

#ifndef I_RTC_DEVICE_H
#define I_RTC_DEVICE_H

#include "../../defines/types.h"
#include "../../defines/TimeType.h"   //ClockMap

//Contrato del hardware RTC (Real-Time Clock). Los driver como RtcCmos
//implementan IDevice + IRtcDevice + IDeviceExport. El servicio Clock (core)
//subscribes al DeviceManager para recibir instancias y las usa para leer
//fecha/hora HW. Los drivers NO se exponen en VFS (sin IProcessHandleProvider).
class IRtcDevice {
public:
    virtual ~IRtcDevice() {}
    //Lectura atomica del RTC — llena todos los campos de ClockMap.
    virtual void getSnapshot(ClockMap& out) = 0;
};

#endif
