#include "IdeDiskDevice.h"
#include "../../../contracts/devices/IIdeDevice.h"
#include "../../../storage/handle/BlockDeviceObject.h"
#include "../../../contracts/devices/deviceids.h"
#include "../../bus/ide/IdeAtaProtocol.h"

IdeDiskDevice::IdeDiskDevice(IIdeDevice* aIde, IdeAtaProtocol* aProtocol)
    : ide(aIde), protocol(aProtocol) {}

void* IdeDiskDevice::queryInterface(u32 iid) {
    if (iid == IID_BLOCK)         return static_cast<IBlockDevice*>(this);
    if (iid == IID_DEVICE_EXPORT) return static_cast<IDeviceExport*>(this);
    if (iid == IID_HANDLE_PROVIDER) return static_cast<IProcessHandleProvider*>(this);
    return 0;
}

int IdeDiskDevice::readBlock(u64 lba, u32 count, char* buffer) {
    return protocol->readSync(ide->channel(), ide->index(), (u32) lba, count, buffer);
}

int IdeDiskDevice::writeBlock(u64 lba, u32 count, char* buffer) {
    return protocol->writeSync(ide->channel(), ide->index(), (u32) lba, count, buffer);
}

int IdeDiskDevice::getDeviceType() { return (int) ATA_HDD; }
u32 IdeDiskDevice::getBlockSize()  { return ide->blockSize(); }

IProcessHandleObject* IdeDiskDevice::createHandle() {
    return new BlockDeviceObject(this);
}
