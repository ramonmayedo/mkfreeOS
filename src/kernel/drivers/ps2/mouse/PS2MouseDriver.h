#ifndef PS2MOUSEDRIVER_H
#define PS2MOUSEDRIVER_H
#include "../../../contracts/managers/IDeviceSubscriber.h"

class IDevice;
class IDeviceManagerPublic;
class IInterruptManagerPublic;

//Driver del mouse PS/2 — subscriber puro. Matchea IPS2Device Mouse y publica
//una instancia funcional PS2MouseDevice. La lógica IRQ + IntelliMouse detect
//vive en el device funcional; este solo es matcher.
class PS2MouseDriver : public IDeviceSubscriber {
public:
    PS2MouseDriver(IInterruptManagerPublic* intr);
    bool onDevice(IDevice* dev, IDeviceManagerPublic* dm) override;
private:
    IInterruptManagerPublic* intr;
};

#endif
