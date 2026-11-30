#include "IdeAtapiCdDevice.h"
#include "../../../contracts/devices/IIdeDevice.h"
#include "../../../storage/handle/BlockDeviceObject.h"
#include "../../../contracts/devices/deviceids.h"
#include "../../bus/ide/IdeAtapiProtocol.h"

IdeAtapiCdDevice::IdeAtapiCdDevice(IIdeDevice* aIde, IdeAtapiProtocol* aProtocol)
    : ide(aIde), protocol(aProtocol) {}

void* IdeAtapiCdDevice::queryInterface(u32 iid) {
    if (iid == IID_BLOCK)           return static_cast<IBlockDevice*>(this);
    if (iid == IID_DEVICE_EXPORT)   return static_cast<IDeviceExport*>(this);
    if (iid == IID_HANDLE_PROVIDER) return static_cast<IProcessHandleProvider*>(this);
    return 0;
}

int IdeAtapiCdDevice::readBlock(u64 lba, u32 count, char* buffer) {
    return protocol->readSector(ide->channel(), ide->index(), (u32) lba, count, buffer);
}

int IdeAtapiCdDevice::writeBlock(u64, u32, char*) {
    return BLOCK_READ_ONLY;
}

int IdeAtapiCdDevice::getDeviceType() { return (int) ATAPI_CDROM; }
u32 IdeAtapiCdDevice::getBlockSize()  { return 2048; }

IProcessHandleObject* IdeAtapiCdDevice::createHandle() {
    return new BlockDeviceObject(this);
}
