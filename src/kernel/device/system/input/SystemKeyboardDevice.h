#ifndef SYSTEMKEYBOARDDEVICE_H
#define SYSTEMKEYBOARDDEVICE_H
#include "../../../contracts/devices/IDevice.h"
#include "../../../contracts/devices/IDeviceExport.h"
#include "../../../contracts/devices/IProcessHandleProvider.h"

class IInputManagerPublic;

//Virtual device del sistema — publica dev/input/keyboard y fabrica
//KeyboardObject cuando el VFS abre el path. Toma IInputManagerPublic* por
//ctor — no conoce la clase concreta InputManager.
class SystemKeyboardDevice : public IDevice, public IDeviceExport, public IProcessHandleProvider {
public:
    SystemKeyboardDevice(IInputManagerPublic* im);
    void* queryInterface(u32 iid) override;
    IProcessHandleObject* createHandle() override;
    const char* getClassName() override { return "input"; }
    const char* getName()      override { return "keyboard"; }
private:
    IInputManagerPublic* im;
};

#endif
