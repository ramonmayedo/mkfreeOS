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

#ifndef PCI_H
#define PCI_H
#include "../../../defines/types.h"
#include "../../../libs/collections/List.h"
#include "../../../contracts/buses/IPciBus.h"
#include "../../../contracts/buses/IBus.h"
#include "../../../contracts/devices/IDevice.h"
#include "../../../contracts/devices/IDeviceExport.h"
#include "PciDevice.h"

class IDeviceManagerPublic;

#define PCI_CONFIG          0xCF8
#define PCI_DATA            0xCFC
#define PCI_VENDOR_DEVICE   0x00
#define PCI_CLASS_SUBCLASS  0x08

//Bus PCI. Descubre hardware y publica cada PciDevice al DeviceManager via
//scan(). Implementa IDevice + IDeviceExport para registrarse en el
//DeviceManager como "dev/bus/pci0". BusManager lo captura por suscripcion
//(filtra IID_BUS) y dispara scan() cuando le toca.
class Pci : public IDevice, public IDeviceExport, public IBus, public IPciBus {
public:
    Pci();
    //IDevice
    void* queryInterface(u32 iid) override;
    //IDeviceExport
    const char* getClassName() override { return "bus"; }
    const char* getName()      override { return "pci"; }
    //IBus — scan lo dispara BusManager. Delega en enumerate() + publica.
    void scan(IDeviceManagerPublic* dm) override;
    //Helpers de bajo nivel — utiles para drivers que necesitan config space.
    u32  read (u32 bus, u32 device, u32 function, u32 offset);
    void write(u32 bus, u32 device, u32 function, u32 offset, u32 data);
    u32  getBarSize(u8 bus, u8 device, u8 function, int barIndex);
    u8   find (u32 vendor, u32 device, u32 *bus, u32 *dev, u32 *function);
    void test();                                                             //legacy — dump por consola
    //IPciBus — devuelve IPciDevice*.
    int         getCountDevice()   override;
    IPciDevice* getDevice(int id)  override;
private:
    void enumerate();          //recorre el bus PCI y llena la lista `devices`
    List<PciDevice*> devices;
};

#endif
