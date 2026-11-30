#ifndef IOUTPUTDEVICE_H
#define IOUTPUTDEVICE_H
#include "IDevice.h"
#include "../../defines/types.h"

//Dispositivo capaz de consumir output: pantalla (framebuffer), LEDs
//(CapsLock/NumLock del teclado), speakers. write() envia el payload al
//hardware.
class IOutputDevice : public IDevice {
public:
    virtual bool write(void* buffer, u32 size) = 0;
};

#endif
