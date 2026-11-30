#include "SystemMouseDevice.h"
#include "MouseObject.h"
#include "../../../contracts/devices/deviceids.h"

SystemMouseDevice::SystemMouseDevice(IInputManagerPublic* aIm) : im(aIm) {}

void* SystemMouseDevice::queryInterface(u32 iid) {
    if (iid == IID_DEVICE_EXPORT)   return static_cast<IDeviceExport*>(this);
    if (iid == IID_HANDLE_PROVIDER) return static_cast<IProcessHandleProvider*>(this);
    return 0;
}

IProcessHandleObject* SystemMouseDevice::createHandle() {
    return new MouseObject(im);
}
