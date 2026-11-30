#ifndef IPCIDEVICE_H
#define IPCIDEVICE_H
#include "IBusDevice.h"
#include "../../defines/types.h"

//Vista PCI-especifica de un dispositivo del bus. Extiende IBusDevice con los
//getters PCI (vendor/device/class + BARs). Un matcher hace:
//   if (bus->type() == BusType::PCI) {
//       IPciDevice* pci = static_cast<IPciDevice*>(bus);
//       if (pci->getVendorId() == ... && pci->getDeviceId() == ...) { ... }
//   }
class IPciDevice : public IBusDevice {
public:
    BusType type() override { return BusType::PCI; }
    virtual u16   getVendorId()               = 0;
    virtual u16   getDeviceId()               = 0;
    virtual u32   getClassCode()              = 0;
    virtual void* getResource(int index)      = 0;
    virtual u32   getResourceSize(int index)  = 0;
};

#endif
