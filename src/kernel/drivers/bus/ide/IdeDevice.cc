#include "IdeDevice.h"
#include "../../../contracts/devices/deviceids.h"

IdeDevice::IdeDevice(IdeChannel* ch, u8 idx, IdeDeviceType t, u32 blockSize)
    : ch_(ch), idx_(idx), type_(t), blockSize_(blockSize) {}

void* IdeDevice::queryInterface(u32 iid) {
    if (iid == IID_IDE_DEVICE)    return static_cast<IIdeDevice*>(this);
    if (iid == IID_DEVICE_EXPORT) return static_cast<IDeviceExport*>(this);
    return 0;
}
