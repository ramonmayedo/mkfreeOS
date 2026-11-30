#include "IdeDiskDriver.h"
#include "IdeDiskDevice.h"
#include "../../../contracts/devices/IDevice.h"
#include "../../../contracts/devices/IIdeDevice.h"
#include "../../../contracts/managers/IDeviceManagerPublic.h"
#include "../../../contracts/devices/deviceids.h"
#include "../../bus/ide/IdeAtaProtocol.h"

IdeDiskDriver::IdeDiskDriver(IdeAtaProtocol* aProtocol) : protocol(aProtocol) {}

bool IdeDiskDriver::onDevice(IDevice* dev, IDeviceManagerPublic* dm) {
    IIdeDevice* ide = (IIdeDevice*) dev->queryInterface(IID_IDE_DEVICE);
    if (!ide) return false;
    if (ide->type() != IdeDeviceType::Ata) return false;
    dm->addDevice(new IdeDiskDevice(ide, protocol));
    return true;
}
