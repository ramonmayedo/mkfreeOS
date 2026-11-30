#ifndef SYSTEMMOUSEDEVICE_H
#define SYSTEMMOUSEDEVICE_H
#include "../../../contracts/devices/IDevice.h"
#include "../../../contracts/devices/IDeviceExport.h"
#include "../../../contracts/devices/IProcessHandleProvider.h"

class IInputManagerPublic;

//Virtual device del sistema — publica dev/input/mouse y fabrica MouseObject
//cuando el VFS abre el path. Toma IInputManagerPublic* por ctor — no conoce
//la clase concreta InputManager.
class SystemMouseDevice : public IDevice, public IDeviceExport, public IProcessHandleProvider {
public:
    SystemMouseDevice(IInputManagerPublic* im);
    void* queryInterface(u32 iid) override;
    IProcessHandleObject* createHandle() override;
    const char* getClassName() override { return "input"; }
    const char* getName()      override { return "mouse"; }
private:
    IInputManagerPublic* im;
};

#endif
