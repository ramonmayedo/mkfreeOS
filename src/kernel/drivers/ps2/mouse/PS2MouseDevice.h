#ifndef PS2MOUSEDEVICE_H
#define PS2MOUSEDEVICE_H
#include "../../../defines/types.h"
#include "../../../contracts/devices/IDevice.h"
#include "../../../contracts/devices/IDeviceExport.h"
#include "../../../contracts/devices/IInputDevice.h"
#include "PS2MouseDecoder.h"

class IPS2Device;
class IInputEventListener;
class IInterruptManagerPublic;

//SYNC con library/includes/input.h::SmouseMap — mismo layout packed.
struct MouseMap {
    int dx;
    int dy;
    int dz;
    u8 buttons;
} __attribute__((packed));

//Device funcional del mouse PS/2. Recibe un IPS2Device raw + IInterrupt manager
//por ctor; el InputManager se auto-inyecta como IInputEventListener via
//IInputDevice::setEventListener() cuando se registra en dm->addDevice(). El IRQ
//publica eventos hacia el listener. NO fabrica handles — dev/input/mouse lo
//publica SystemMouseDevice. Aparece en el VFS como dev/input/ps2-mouseN
//(visible, no abrible — no handle).
class PS2MouseDevice : public IDevice, public IInputDevice, public IDeviceExport {
public:
    PS2MouseDevice(IPS2Device* dev, IInterruptManagerPublic* intr);
    void initialize();
    void IRQ();

    //IDevice
    void* queryInterface(u32 iid) override;
    //IInputDevice
    int  read(void* buffer, u32 size) override { (void)buffer; (void)size; return 0; }
    void setEventListener(IInputEventListener* l) override { listener = l; }
    //IDeviceExport
    const char* getClassName() override { return "input"; }
    const char* getName()      override { return "ps2-mouse"; }

private:
    IPS2Device*              dev;
    IInputEventListener*     listener;
    IInterruptManagerPublic* intr;
    PS2MouseDecoder          decoder;
    u32 state;
    //Helpers de secuencia PS/2 — usan dev->readStatus/readData/sendCommand
    u8   waitReadData();
    void waitOutPut();
    void waitInPut();
    void write(u8 data);   //envia comando al mouse (dev->sendCommand routea 0xD4)
    u8   read();
    void ack();
};

#endif
