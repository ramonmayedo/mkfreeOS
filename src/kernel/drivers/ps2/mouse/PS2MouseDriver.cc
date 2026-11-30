#include "PS2MouseDriver.h"
#include "PS2MouseDevice.h"
#include "../../../contracts/devices/IDevice.h"
#include "../../../contracts/devices/IPS2Device.h"
#include "../../../contracts/devices/deviceids.h"
#include "../../../contracts/managers/IDeviceManagerPublic.h"

PS2MouseDriver::PS2MouseDriver(IInterruptManagerPublic* aIntr) : intr(aIntr) {}

bool PS2MouseDriver::onDevice(IDevice* dev, IDeviceManagerPublic* dm) {
    IPS2Device* ps2 = (IPS2Device*) dev->queryInterface(IID_PS2_DEVICE);
    if (!ps2 || ps2->type() != Ps2DeviceType::Mouse) return false;
    PS2MouseDevice* ms = new PS2MouseDevice(ps2, intr);
    dm->addDevice(ms);   //dispara InputManager::onDevice → setEventListener(listener)
    ms->initialize();     //ahora IRQ registra; listener ya seteado
    return true;
}
