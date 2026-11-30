#ifndef PS2KEYBOARDDEVICE_H
#define PS2KEYBOARDDEVICE_H
#include "../../../contracts/devices/IDevice.h"
#include "../../../contracts/devices/IDeviceExport.h"
#include "../../../contracts/devices/IInputDevice.h"
#include "PS2KeyboardDecoder.h"

class IPS2Device;
class IInputEventListener;
class IInterruptManagerPublic;

//Device funcional del teclado PS/2. Recibe un IPS2Device raw + IInterrupt
//manager por ctor; el InputManager se auto-inyecta como IInputEventListener
//via IInputDevice::setEventListener() cuando se registra en dm->addDevice().
//El IRQ publica eventos hacia el listener. NO fabrica handles — el path
//abrible del sistema es dev/input/keyboard vía SystemKeyboardDevice.
//Aparece en el VFS como dev/input/ps2-keyboardN (visible, no abrible — no handle).
class PS2KeyboardDevice : public IDevice, public IInputDevice, public IDeviceExport {
public:
    PS2KeyboardDevice(IPS2Device* dev, IInterruptManagerPublic* intr);
    void initialize();
    void IRQ();

    //IDevice
    void* queryInterface(u32 iid) override;
    //IInputDevice
    int  read(void* buffer, u32 size) override { (void)buffer; (void)size; return 0; }
    void setEventListener(IInputEventListener* l) override { listener = l; }
    //IDeviceExport
    const char* getClassName() override { return "input"; }
    const char* getName()      override { return "ps2-keyboard"; }

private:
    IPS2Device*              dev;
    IInputEventListener*     listener;   //sink de eventos IRQ — seteado por InputManager en onDevice
    IInterruptManagerPublic* intr;
    PS2KeyboardDecoder       decoder;
};

#endif
