#ifndef PS2DEVICE_H
#define PS2DEVICE_H
#include "../../../contracts/devices/IPS2Device.h"
#include "../../../contracts/devices/IDevice.h"
#include "../../../contracts/devices/IDeviceExport.h"

class Ps2Controller;

//Raw device en el bus PS/2 — publicado por Ps2Controller::scan una vez por
//puerto (keyboard=1, mouse=2). Los drivers (PS2KeyboardDriver / PS2MouseDriver)
//lo captan por suscripcion, filtran por type() y crean el device funcional.
//Encapsula el routing: sendCommand al puerto 2 prefija con 0xD4 internamente.
//Aparece en el VFS como dev/ps2/deviceN (raw del bus, visible, no abrible).
class Ps2Device : public IPS2Device, public IDevice, public IDeviceExport {
public:
    Ps2Device(Ps2Controller* ctrl, Ps2DeviceType type, u8 port);

    //IDevice
    void* queryInterface(u32 iid) override;
    //IDeviceExport
    const char* getClassName() override { return "ps2"; }
    const char* getName()      override { return "device"; }
    //IPS2Device
    Ps2DeviceType type()          override { return type_; }
    u8            port()          override { return port_; }
    void          sendCommand(u8 cmd) override;
    u8            readData()      override;
    u8            readStatus()    override;

private:
    Ps2Controller* ctrl;
    Ps2DeviceType  type_;
    u8             port_;
};

#endif
