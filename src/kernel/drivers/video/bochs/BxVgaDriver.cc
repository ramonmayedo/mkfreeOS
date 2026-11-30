#include "BxVgaDriver.h"
#include "BochsVgaDevice.h"
#include "../../../contracts/devices/IDevice.h"
#include "../../../contracts/managers/IDeviceManagerPublic.h"
#include "../../../contracts/managers/IMemoryManagerPublic.h"
#include "../../../contracts/buses/IBusDevice.h"
#include "../../../contracts/buses/IPciDevice.h"
#include "../../../contracts/buses/BusType.h"
#include "../../../contracts/devices/deviceids.h"
#include "../../../contracts/buses/pci/PciIds.h"   //PCI_CLASS_DISPLAY

BxVgaDriver::BxVgaDriver(IMemoryManagerPublic* aMem) : mem(aMem) {}

bool BxVgaDriver::onDevice(IDevice* dev, IDeviceManagerPublic* dm) {
    IBusDevice* bus = (IBusDevice*) dev->queryInterface(IID_BUS_DEVICE);
    if (!bus) return false;
    if (bus->type() != BusType::PCI) return false;
    IPciDevice* pci = static_cast<IPciDevice*>(bus);
    if (pci->getClassCode() != PCI_CLASS_DISPLAY) return false;
    if (pci->getVendorId()  != BOCHS_VBE_VENDOR)  return false;
    if (pci->getDeviceId()  != BOCHS_VBE_DEVICE)  return false;
    BochsVgaDevice* device = new BochsVgaDevice(pci, mem);
    if (!device->isPresent()) { delete device; return false; }
    dm->addDevice(device);
    return true;
}
