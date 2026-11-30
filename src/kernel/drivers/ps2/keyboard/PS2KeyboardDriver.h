#ifndef PS2KEYBOARDDRIVER_H
#define PS2KEYBOARDDRIVER_H
#include "../../../contracts/managers/IDeviceSubscriber.h"

class IDevice;
class IDeviceManagerPublic;
class IInterruptManagerPublic;

//Driver del teclado PS/2 — subscriber puro. Matchea IPS2Device Keyboard y
//publica una instancia funcional PS2KeyboardDevice. La lógica IRQ + decoder
//vive en el device funcional; este solo es matcher.
class PS2KeyboardDriver : public IDeviceSubscriber {
public:
    PS2KeyboardDriver(IInterruptManagerPublic* intr);
    bool onDevice(IDevice* dev, IDeviceManagerPublic* dm) override;
private:
    IInterruptManagerPublic* intr;
};

#endif
