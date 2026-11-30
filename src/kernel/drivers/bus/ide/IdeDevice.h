#ifndef IDEDEVICE_H
#define IDEDEVICE_H
#include "../../../defines/types.h"
#include "../../../contracts/devices/IDevice.h"
#include "../../../contracts/devices/IDeviceExport.h"
#include "../../../contracts/devices/IIdeDevice.h"

class IdeChannel;

//Raw device descubierto en el bus IDE — publicado por IdeController::scan
//uno por cada slot ocupado (ATA o ATAPI). Se registra en el DeviceManager
//como "dev/ide/deviceN". Los drivers de storage (IdeDiskDriver / IdeAtapiCdDriver)
//lo captan por suscripción, chequean type() y crean el device funcional.
class IdeDevice : public IDevice, public IDeviceExport, public IIdeDevice {
public:
    IdeDevice(IdeChannel* ch, u8 idx, IdeDeviceType t, u32 blockSize);
    //IDevice
    void* queryInterface(u32 iid) override;
    //IDeviceExport
    const char* getClassName() override { return "ide"; }
    const char* getName()      override { return "device"; }
    //IIdeDevice
    IdeDeviceType type()      override { return type_; }
    IdeChannel*   channel()   override { return ch_; }
    u8            index()     override { return idx_; }
    u32           blockSize() override { return blockSize_; }
private:
    IdeChannel*   ch_;
    u8            idx_;
    IdeDeviceType type_;
    u32           blockSize_;
};

#endif
