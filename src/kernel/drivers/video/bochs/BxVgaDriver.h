#ifndef BXVGADRIVER_H
#define BXVGADRIVER_H
#include "../../../contracts/managers/IDeviceSubscriber.h"

class IDevice;
class IDeviceManagerPublic;
class IMemoryManagerPublic;

//Driver Bochs VBE — subscriber puro. Matchea IBusDevice de type PCI con
//vendor/device de Bochs VBE (0x1234/0x1111) y publica una BochsVgaDevice.
//Sin dual-role: separado en (driver matcher) + (device funcional) para
//consistencia con IdeDiskDriver/IdeDiskDevice. Recibe el memory manager
//publico por ctor y lo inyecta al device.
class BxVgaDriver : public IDeviceSubscriber {
public:
    BxVgaDriver(IMemoryManagerPublic* mem);
    bool onDevice(IDevice* dev, IDeviceManagerPublic* dm) override;
private:
    IMemoryManagerPublic* mem;
};

#endif
