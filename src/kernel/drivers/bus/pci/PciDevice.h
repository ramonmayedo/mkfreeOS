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

#ifndef PCIDEVICE_H
#define PCIDEVICE_H
#include "../../../defines/types.h"
#include "../../../contracts/buses/IPciDevice.h"
#include "../../../contracts/devices/IDeviceExport.h"

class Pci;

//Dispositivo PCI descubierto por Pci::enumerate(). Implementa IPciDevice (que
//a su vez es IBusDevice, que a su vez es IDevice) + IDeviceExport para
//publicarse en el DeviceManager como "dev/pci/deviceN". Los matchers genericos
//lo ven como IBusDevice (discriminan por type()); los especificos de PCI
//hacen static_cast a IPciDevice para leer vendor/device/class/BARs.
class PciDevice : public IPciDevice, public IDeviceExport {
public:
    //Localizacion en el bus
    u8  bus;
    u8  device;
    u8  function;
    //Identidad
    u16 vendorId;
    u16 deviceId;
    //Clase
    u8  classCode;
    u8  subClass;
    u8  progIf;
    u8  revision;
    //Recursos
    u32 bar[6];
    u8  irq;
    //Backref al bus padre — permite getResourceSize sin depender de un global.
    Pci* owner;

    //IDevice (via IBusDevice)
    void* queryInterface(u32 iid)    override;
    //IDeviceExport
    const char* getClassName()       override { return "pci"; }
    const char* getName()            override { return "device"; }
    //IPciDevice
    u16   getVendorId()              override { return vendorId; }
    u16   getDeviceId()              override { return deviceId; }
    u32   getClassCode()             override { return (u32) classCode; }
    void* getResource(int index)     override;
    u32   getResourceSize(int index) override;
};

#endif
