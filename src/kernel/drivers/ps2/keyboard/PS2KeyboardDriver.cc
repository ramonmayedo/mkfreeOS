#include "PS2KeyboardDriver.h"
#include "PS2KeyboardDevice.h"
#include "../../../contracts/devices/IDevice.h"
#include "../../../contracts/devices/IPS2Device.h"
#include "../../../contracts/devices/deviceids.h"
#include "../../../contracts/managers/IDeviceManagerPublic.h"

PS2KeyboardDriver::PS2KeyboardDriver(IInterruptManagerPublic* aIntr) : intr(aIntr) {}

bool PS2KeyboardDriver::onDevice(IDevice* dev, IDeviceManagerPublic* dm) {
    IPS2Device* ps2 = (IPS2Device*) dev->queryInterface(IID_PS2_DEVICE);
    if (!ps2 || ps2->type() != Ps2DeviceType::Keyboard) return false;
    PS2KeyboardDevice* kbd = new PS2KeyboardDevice(ps2, intr);
    dm->addDevice(kbd);   //dispara InputManager::onDevice → setEventListener(listener)
    kbd->initialize();     //ahora IRQ registra; listener ya seteado
    return true;
}
