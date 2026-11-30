#ifndef VIDEODEVICEOBJECT_H
#define VIDEODEVICEOBJECT_H
#include "../../../contracts/object/IProcessHandleObject.h"
#include "../../../contracts/devices/IVideoIoctl.h"

class IVideoDevice;
class IRenderer;

//Handle POSIX per-process para un dispositivo de video. Fabricado por
//IVideoDevice::createHandle() cuando el VFS resuelve un path del namespace
//video. Cachea un IRenderer que el device fabrica (CPU/GPU segun driver),
//y lo usa para servir los ioctl VIDEO_*.
//
//Refcount heredado de IProcessHandleObject; sin close() override.
class VideoDeviceObject : public IProcessHandleObject {
public:
    explicit VideoDeviceObject(IVideoDevice* dev);
    ~VideoDeviceObject() override;

    int ioctl(u32 cmd, void* arg) override;
    const char* typeName() const override { return "video"; }

private:
    IVideoDevice* device;
    IRenderer*    renderer;
};

#endif
