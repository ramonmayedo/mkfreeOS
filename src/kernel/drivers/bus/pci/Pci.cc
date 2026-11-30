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

#include "Pci.h"
#include "../../../architecture/arch.h"
#include "../../../core/score.h"
#include "../../../contracts/devices/deviceids.h"
#include "../../../contracts/managers/IDeviceManagerPublic.h"

extern KernelCore core;
extern Arch  arch;

Pci::Pci() {
}

void* Pci::queryInterface(u32 iid) {
    if (iid == IID_BUS)           return static_cast<IBus*>(this);
    if (iid == IID_DEVICE_EXPORT) return static_cast<IDeviceExport*>(this);
    return 0;
}

u32 Pci::read(u32 bus, u32 device, u32 function, u32 offset) {
    u32 reg = 0x80000000;
    reg |= (bus & 0xFF) << 16;
    reg |= (device & 0x1F) << 11;
    reg |= (function & 0x7) << 8;
    reg |= (offset & 0xFF) & 0xFC;
    arch.io->write32(PCI_CONFIG, reg);
    return arch.io->read32(PCI_DATA);
}

void Pci::write(u32 bus, u32 device, u32 function, u32 offset, u32 data) {
    u32 reg = 0x80000000;
    reg |= (bus & 0xFF) << 16;
    reg |= (device & 0x1F) << 11;
    reg |= (function & 0x7) << 8;
    reg |= offset & 0xFC;
    arch.io->write32(PCI_CONFIG, reg);
    arch.io->write32(PCI_DATA, data);
}

u32 Pci::getBarSize(u8 bus, u8 device, u8 function, int barIndex) {
    u32 offset   = 0x10 + (u32)barIndex * 4;
    u32 original = read(bus, device, function, offset);
    write(bus, device, function, offset, 0xFFFFFFFF);
    u32 masked   = read(bus, device, function, offset);
    write(bus, device, function, offset, original);
    u32 addrMask = (original & 1) ? 0xFFFFFFFC : 0xFFFFFFF0;  //IO vs Memory BAR
    u32 sizeMask = masked & addrMask;
    return sizeMask ? (~sizeMask + 1) : 0;
}

void Pci::test() {
    u32 vend_dev, b, d, f;
    for (b = 0; b < 256; b++)
        for (d = 0; d < 32; d++)
            for (f = 0; f < 8; f++) {
                vend_dev = read(b, d, f, PCI_VENDOR_DEVICE);
                if (vend_dev != 0xFFFFFFFF)
                    core.log.printf("[%i:%i.%i] %i:%i/n", b, d, f, vend_dev & 0xFFFF, vend_dev >> 16);
            }
}

u8 Pci::find(u32 vendor, u32 device, u32* bus, u32* dev, u32* function) {
    u32 vend_dev, b, d, f, my_vend_dev;
    my_vend_dev = (vendor & 0xFFFF) | (device << 16);

    for (b = 0; b < 256; b++)
        for (d = 0; d < 32; d++)
            for (f = 0; f < 8; f++) {
                vend_dev = read(b, d, f, PCI_VENDOR_DEVICE);
                if (vend_dev == my_vend_dev) {
                    *bus = b;
                    *dev = d;
                    *function = f;
                    return true;
                }
            }
    return false;
}

int Pci::getCountDevice() {
    return devices.count();
}

IPciDevice* Pci::getDevice(int id) {
    if (id < 0 || id >= devices.count()) return 0;
    return devices.getItem(id);   //PciDevice* is-a IPciDevice*
}

//Recorre el bus PCI completo y aloca un PciDevice por cada dispositivo presente.
void Pci::enumerate() {
    devices.initialize();
    for (u32 b = 0; b < 256; b++)
        for (u32 d = 0; d < 32; d++)
            for (u32 f = 0; f < 8; f++) {
                u32 vd = read(b, d, f, PCI_VENDOR_DEVICE);
                if ((vd & 0xFFFF) == 0xFFFF) continue;   //no device
                PciDevice *dev = new PciDevice;
                dev->bus       = (u8) b;
                dev->device    = (u8) d;
                dev->function  = (u8) f;
                dev->vendorId  = (u16)(vd & 0xFFFF);
                dev->deviceId  = (u16)((vd >> 16) & 0xFFFF);
                u32 cls        = read(b, d, f, PCI_CLASS_SUBCLASS);
                dev->revision  = (u8)(cls & 0xFF);
                dev->progIf    = (u8)((cls >> 8) & 0xFF);
                dev->subClass  = (u8)((cls >> 16) & 0xFF);
                dev->classCode = (u8)((cls >> 24) & 0xFF);
                for (int i = 0; i < 6; i++)
                    dev->bar[i] = read(b, d, f, 0x10 + i * 4);
                u32 irqLine    = read(b, d, f, 0x3C);
                dev->irq       = (u8)(irqLine & 0xFF);
                dev->owner     = this;   //backref para getResourceSize
                devices.add(dev);
            }
}

//IBus — enumera el bus y publica cada PciDevice descubierto para introspeccion
//y matching. Los drivers suscritos al DeviceManager los reciben via onDevice.
void Pci::scan(IDeviceManagerPublic* dm) {
    enumerate();
    for (int i = 0; i < devices.count(); i++)
        dm->addDevice(devices.getItem(i));
}
