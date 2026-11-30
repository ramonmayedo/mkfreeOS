#include "DeviceManager.h"
#include "../../contracts/managers/IDeviceSubscriber.h"
//#include "IDevice.h"                            // → contracts/devices/
#include "../../contracts/devices/IDevice.h"
#include "../../contracts/devices/IDeviceInfo.h"
#include "../../contracts/devices/IDeviceExport.h"
#include "../../contracts/devices/IProcessHandleProvider.h"
#include "../vfs/DirectoryObject.h"
//#include "../info/DeviceInfoObject.h"   // → core/device/info/
#include "info/DeviceInfoObject.h"
#include "../../contracts/devices/deviceids.h"
#include "../../contracts/filesystem/IFileSystem.h"   //ATTRK_DIRECTORY, ATTRK_ARCHIVE
//#include "../../storage/filesystem/IFileSystem.h"   // → contracts/filesystem/
#include "../../libs/string/kstring.h"
#include "../../libs/string/kconversion.h"
#include "../score.h"

extern KernelCore core;

void DeviceManager::initialize() {
    //Ya no se auto-registra en el VFS — de eso se encarga DeviceNamespace
    //(IVirtualMount de "dev/") que envuelve a este manager.
    _concurrent = false;
}

//Post arch.interrupt->initialize(): sti unconditional del SpinlockIrq::unlock
//ya no dispara IRQ sin handler. Ver Fase 2.7.4-fix.
void DeviceManager::enableConcurrency() {
    _concurrent = true;
}

IProcessHandleObject* DeviceManager::openRootDirectory() {
    DirectoryObject* dir = new DirectoryObject();
    if (_concurrent) lock.lock();
    int n = families.count();
    for (int i = 0; i < n; i++) {
        DeviceFamily* f = families.getItem(i);
        if (!dir->hasEntry(f->className))
            dir->addEntry(f->className, ATTRK_DIRECTORY);
    }
    if (_concurrent) lock.unlock();
    return dir;
}

IProcessHandleObject* DeviceManager::openCategoryDirectory(const char* cat) {
    DirectoryObject* dir = new DirectoryObject();
    KConversion conv;
    char nameBuf[64];
    char idxStr[12];
    if (_concurrent) lock.lock();
    int n = devices.count();
    for (int i = 0; i < n; i++) {
        DeviceEntry* e = devices.getItem(i);
        if (!KString::equals(e->className, cat)) continue;
        u32 baseLen = KString::length(e->baseName);
        u32 pos = 0;
        for (u32 j = 0; j < baseLen && pos < 60; j++, pos++) nameBuf[pos] = e->baseName[j];
        conv.IntToStrChar((int) e->index, idxStr);
        for (int j = 0; idxStr[j] && pos < 63; j++, pos++) nameBuf[pos] = idxStr[j];
        nameBuf[pos] = 0;
        dir->addEntry(nameBuf, ATTRK_ARCHIVE);
    }
    if (_concurrent) lock.unlock();
    return dir;
}

void DeviceManager::subscribe(IDeviceSubscriber* s) {
    if (_concurrent) lock.lock();
    subscribers.add(s);
    if (_concurrent) lock.unlock();
}

void DeviceManager::addDevice(IDevice* device) {
    if (!device) return;

    //IDeviceExport es opcional — sin él el device NO aparece en el namespace
    //VFS (raw / interno), pero los subscribers sí son notificados.
    IDeviceExport* info = (IDeviceExport*) device->queryInterface(IID_DEVICE_EXPORT);

    //Snapshot de subscribers bajo lock; notify FUERA del lock (callback
    //puede tomar otros locks: heap, VFS, etc.).
    static const int MAX_SUBS = 32;
    IDeviceSubscriber* subs[MAX_SUBS];
    int m = 0;

    if (_concurrent) lock.lock();
    if (info) {
        const char* className = info->getClassName();
        const char* baseName  = info->getName();
        //allocateIndex bajo el mismo lock — coordinacion families/devices atomica.
        u32 index = allocateIndexLocked(className, baseName);
        devices.add(new DeviceEntry{ className, baseName, index, device });
    }
    int n = subscribers.count();
    m = n < MAX_SUBS ? n : MAX_SUBS;
    for (int i = 0; i < m; i++) subs[i] = subscribers.getItem(i);
    if (_concurrent) lock.unlock();

    for (int i = 0; i < m; i++)
        subs[i]->onDevice(device, this);
}

//Precondition: caller tiene el lock tomado (en modo concurrent).
u32 DeviceManager::allocateIndexLocked(const char* className, const char* baseName) {
    int n = families.count();
    for (int i = 0; i < n; i++) {
        DeviceFamily* f = families.getItem(i);
        if (!KString::equals(f->className, className)) continue;
        if (!KString::equals(f->baseName,  baseName))  continue;
        return f->nextIndex++;
    }
    families.add(new DeviceFamily{ className, baseName, 1 });
    return 0;
}

u32 DeviceManager::allocateIndex(const char* className, const char* baseName) {
    //Wrapper publico legacy — no usado ya (addDevice usa allocateIndexLocked).
    if (_concurrent) lock.lock();
    u32 idx = allocateIndexLocked(className, baseName);
    if (_concurrent) lock.unlock();
    return idx;
}

IDevice* DeviceManager::getDevice(const char* category, const char* device) {
    KConversion conv;
    char idxStr[12];
    if (_concurrent) lock.lock();
    int n = devices.count();
    IDevice* found = nullptr;
    for (int i = 0; i < n; i++) {
        DeviceEntry* e = devices.getItem(i);
        if (!KString::equals(e->className, category)) continue;
        u32 baseLen = KString::length(e->baseName);
        if (!KString::equalsN(e->baseName, device, baseLen)) continue;
        conv.IntToStrChar((int) e->index, idxStr);
        if (!KString::equals(idxStr, device + baseLen))      continue;
        found = e->device;
        break;
    }
    if (_concurrent) lock.unlock();
    return found;
}

IProcessHandleObject* DeviceManager::createHandle(IDevice* device) {
    if (!device) return nullptr;
    IProcessHandleProvider* provider =
        (IProcessHandleProvider*) device->queryInterface(IID_HANDLE_PROVIDER);
    if (!provider) return nullptr;
    return provider->createHandle();
}

IProcessHandleObject* DeviceManager::openDeviceDirectory(IDevice* device) {
    DirectoryObject* dir = new DirectoryObject();
    if (device && device->queryInterface(IID_DEVICE_INFO))
        dir->addEntry("info", ATTRK_ARCHIVE);
    return dir;
}

IProcessHandleObject* DeviceManager::createInfoHandle(IDevice* device) {
    if (!device) return nullptr;
    IDeviceInfo* info = (IDeviceInfo*) device->queryInterface(IID_DEVICE_INFO);
    if (!info) return nullptr;
    return new DeviceInfoObject(info);
}
