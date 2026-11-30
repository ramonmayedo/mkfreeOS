#ifndef IPS2CONTROLLER_H
#define IPS2CONTROLLER_H
#include "../../../defines/types.h"

//Bus PS/2 (Intel 8042). Abstrae los puertos 0x60 (data) y 0x64 (status/cmd).
//Los drivers (keyboard, mouse) consumen esta interfaz — no conocen puertos.
class IPS2Controller {
public:
    virtual ~IPS2Controller() {}
    virtual void initialize() = 0;
    virtual u8   readData()   = 0;   //port 0x60
    virtual u8   readStatus() = 0;   //port 0x64
    virtual void writeData (u8 data) = 0;
    virtual void writeCommand(u8 cmd) = 0;   //port 0x64 (write)
};

#endif
