#include "Ps2Device.h"
#include "Ps2Controller.h"
#include "../../../contracts/devices/deviceids.h"

Ps2Device::Ps2Device(Ps2Controller* aCtrl, Ps2DeviceType aType, u8 aPort)
    : ctrl(aCtrl), type_(aType), port_(aPort) {}

void* Ps2Device::queryInterface(u32 iid) {
    if (iid == IID_PS2_DEVICE)    return static_cast<IPS2Device*>(this);
    if (iid == IID_DEVICE_EXPORT) return static_cast<IDeviceExport*>(this);
    return 0;
}

void Ps2Device::sendCommand(u8 cmd) {
    if (port_ == 2) ctrl->writeCommand(0xD4);
    ctrl->writeData(cmd);
}

u8 Ps2Device::readData()   { return ctrl->readData(); }
u8 Ps2Device::readStatus() { return ctrl->readStatus(); }
