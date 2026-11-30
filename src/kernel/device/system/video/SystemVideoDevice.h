#ifndef SYSTEMVIDEODEVICE_H
#define SYSTEMVIDEODEVICE_H
#include "../../../contracts/devices/IDevice.h"
#include "../../../contracts/devices/IDeviceExport.h"
#include "../../../contracts/devices/IProcessHandleProvider.h"

class IVideoManagerPublic;

//Virtual device del sistema — publica dev/video/primary0 y fabrica un
//VideoDeviceObject bindeado al device primario del VideoManager. Toma
//IVideoManagerPublic* por ctor; no conoce la clase concreta.
class SystemVideoDevice : public IDevice, public IDeviceExport, public IProcessHandleProvider {
public:
    SystemVideoDevice(IVideoManagerPublic* vm);
    void* queryInterface(u32 iid) override;
    IProcessHandleObject* createHandle() override;
    const char* getClassName() override { return "video"; }
    const char* getName()      override { return "primary"; }
private:
    IVideoManagerPublic* vm;
};

#endif
