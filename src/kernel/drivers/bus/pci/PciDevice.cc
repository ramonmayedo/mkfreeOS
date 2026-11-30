#include "PciDevice.h"
#include "Pci.h"
#include "../../../contracts/devices/deviceids.h"

void* PciDevice::queryInterface(u32 iid) {
    if (iid == IID_DEVICE_EXPORT) return static_cast<IDeviceExport*>(this);
    if (iid == IID_BUS_DEVICE)    return static_cast<IBusDevice*>(this);
    return 0;
}

void* PciDevice::getResource(int index) {
    if (index < 0 || index >= 6) return 0;
    //Base fisica del BAR (mascaramos flags de I/O vs MMIO y prefetch bits).
    return (void*) (bar[index] & 0xFFFFFFF0);
}

u32 PciDevice::getResourceSize(int index) {
    if (!owner) return 0;
    return owner->getBarSize(bus, device, function, index);
}
