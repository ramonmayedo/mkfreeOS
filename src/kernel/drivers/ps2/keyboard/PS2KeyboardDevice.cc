#include "PS2KeyboardDevice.h"
#include "../../../contracts/devices/IPS2Device.h"
#include "../../../contracts/devices/IInputEventListener.h"
#include "../../../contracts/devices/deviceids.h"
#include "../../../contracts/managers/IInterruptManagerPublic.h"
#include "../../../architecture/IrqLines.h"

PS2KeyboardDevice::PS2KeyboardDevice(IPS2Device* aDev, IInterruptManagerPublic* aIntr)
    : dev(aDev), listener(0), intr(aIntr) {}

void PS2KeyboardDevice::initialize() {
    intr->registerHandler(IRQ_KEYBOARD,
        [](void* ctx, IrqLine) { ((PS2KeyboardDevice*)ctx)->IRQ(); }, this);
}

void PS2KeyboardDevice::IRQ() {
    u8 status = dev->readStatus();
    if ((status & 0x1) && (status & 0x20) == 0x0) {
        InputEvent e;
        if (decoder.decode(dev->readData(), e) && listener) {
            listener->onInputEvent(e);
        }
    }
}

void* PS2KeyboardDevice::queryInterface(u32 iid) {
    if (iid == IID_INPUT)         return static_cast<IInputDevice*>(this);
    if (iid == IID_DEVICE_EXPORT) return static_cast<IDeviceExport*>(this);
    return 0;
}
