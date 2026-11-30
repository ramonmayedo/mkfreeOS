#ifndef PS2CONTROLLER_H
#define PS2CONTROLLER_H
#include "IPS2Controller.h"
#include "../../../contracts/devices/IDevice.h"
#include "../../../contracts/devices/IDeviceExport.h"
#include "../../../contracts/buses/IBus.h"

class IDeviceManagerPublic;

//Bus PS/2 (Intel 8042). Wrapper de I/O sobre 0x60/0x64 (IPS2Controller) +
//IBus para descubrimiento por BusManager. scan() publica dos Ps2Device raw
//(keyboard puerto 1, mouse puerto 2). Aparece como "dev/bus/ps2" en el
//DeviceManager.
class Ps2Controller : public IPS2Controller, public IDevice, public IDeviceExport, public IBus {
public:
    //IPS2Controller (I/O interno)
    void initialize() override;
    u8   readData()   override;
    u8   readStatus() override;
    void writeData (u8 data) override;
    void writeCommand(u8 cmd) override;
    //IDevice
    void* queryInterface(u32 iid) override;
    //IDeviceExport
    const char* getClassName() override { return "bus"; }
    const char* getName()      override { return "ps2"; }
    //IBus — publica los 2 raw devices (keyboard + mouse).
    void scan(IDeviceManagerPublic* dm) override;
};

#endif
