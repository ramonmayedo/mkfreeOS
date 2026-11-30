#include "IdeAtapiCdDriver.h"
#include "IdeAtapiCdDevice.h"
#include "../../../contracts/devices/IDevice.h"
#include "../../../contracts/devices/IIdeDevice.h"
#include "../../../contracts/managers/IDeviceManagerPublic.h"
#include "../../../contracts/devices/deviceids.h"
#include "../../bus/ide/IdeAtapiProtocol.h"

IdeAtapiCdDriver::IdeAtapiCdDriver(IdeAtapiProtocol* aProtocol) : protocol(aProtocol) {}

bool IdeAtapiCdDriver::onDevice(IDevice* dev, IDeviceManagerPublic* dm) {
    IIdeDevice* ide = (IIdeDevice*) dev->queryInterface(IID_IDE_DEVICE);
    if (!ide) return false;
    if (ide->type() != IdeDeviceType::Atapi) return false;
    dm->addDevice(new IdeAtapiCdDevice(ide, protocol));
    return true;
}
