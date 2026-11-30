#include "DeviceNamespace.h"
#include "DeviceManager.h"
#include "../score.h"
#include "../../libs/string/kpath.h"

extern KernelCore core;

void DeviceNamespace::initialize(VirtualFileSystem* fs) {
    fs->addMount(this);
}

IProcessHandleObject* DeviceNamespace::open(const char* path, int flags) {
    (void) flags;
    KPath p(path);

    if (p.empty())                                return core.deviceManager.openRootDirectory();
    if (!p.hasPart(1) && !p.trailingSlash())      return nullptr;  //sin '/' → invalido
    if (!p.hasPart(1) &&  p.trailingSlash())      return core.deviceManager.openCategoryDirectory(p.part(0));

    IDevice* d = core.deviceManager.getDevice(p.part(0), p.part(1));
    if (!d) return nullptr;

    if (!p.hasPart(2) && !p.trailingSlash())      return core.deviceManager.createHandle(d);
    if (!p.hasPart(2) &&  p.trailingSlash())      return core.deviceManager.openDeviceDirectory(d);
    if ( p.hasPart(2) &&  p.partIs(2, "info"))    return core.deviceManager.createInfoHandle(d);
    return nullptr;
}
