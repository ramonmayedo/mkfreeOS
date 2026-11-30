#include "SystemVideoDevice.h"
#include "../../../contracts/managers/IVideoManagerPublic.h"
#include "../../../contracts/devices/deviceids.h"
#include "VideoDeviceObject.h"

SystemVideoDevice::SystemVideoDevice(IVideoManagerPublic* aVm) : vm(aVm) {}

void* SystemVideoDevice::queryInterface(u32 iid) {
    if (iid == IID_DEVICE_EXPORT)   return static_cast<IDeviceExport*>(this);
    if (iid == IID_HANDLE_PROVIDER) return static_cast<IProcessHandleProvider*>(this);
    return 0;
}

IProcessHandleObject* SystemVideoDevice::createHandle() {
    return new VideoDeviceObject(vm->getPrimary());
}
