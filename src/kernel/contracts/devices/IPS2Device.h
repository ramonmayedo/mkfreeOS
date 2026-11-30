#ifndef IPS2DEVICE_H
#define IPS2DEVICE_H
#include "../../defines/types.h"
#include "../buses/ps2/Ps2DeviceType.h"

//Raw device en el bus PS/2 — publicado por Ps2Controller::scan.
//Encapsula puerto + routing: sendCommand hacia el puerto 2 (mouse) usa el
//prefix 0xD4 internamente. readData/readStatus quedan raw — los drivers
//deciden el polling apropiado (mouse polea, keyboard usa IRQ).
class IPS2Device {
public:
    virtual ~IPS2Device() {}
    virtual Ps2DeviceType type()              = 0;
    virtual u8            port()              = 0;   //1 (keyboard) o 2 (mouse)
    virtual void          sendCommand(u8 cmd) = 0;
    virtual u8            readData()          = 0;
    virtual u8            readStatus()        = 0;
};

#endif
