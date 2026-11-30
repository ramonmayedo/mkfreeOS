#include "SystemKeyboardDevice.h"
#include "KeyboardObject.h"
#include "../../../contracts/devices/deviceids.h"

SystemKeyboardDevice::SystemKeyboardDevice(IInputManagerPublic* aIm) : im(aIm) {}

void* SystemKeyboardDevice::queryInterface(u32 iid) {
    if (iid == IID_DEVICE_EXPORT)   return static_cast<IDeviceExport*>(this);
    if (iid == IID_HANDLE_PROVIDER) return static_cast<IProcessHandleProvider*>(this);
    return 0;
}

IProcessHandleObject* SystemKeyboardDevice::createHandle() {
    return new KeyboardObject(im);
}
