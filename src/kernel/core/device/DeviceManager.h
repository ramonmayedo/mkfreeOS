#pragma once
#include "../../defines/types.h"
#include "../../libs/collections/List.h"
#include "../../core/sync/Spinlock.h"
#include "../../contracts/managers/IDeviceManagerPublic.h"

class IDevice;
class IDeviceSubscriber;
class IProcessHandleObject;

//Bus central de dispositivos. Desacopla drivers de managers via addDevice()
//+ broadcast a IDeviceSubscriber. Mantiene un namespace "className/
//baseName<index>" para lookup por nombre (getDevice) y fabrica handles POSIX
//via IProcessHandleProvider (createHandle).
//
//IDeviceExport es OBLIGATORIO: un device sin él es rechazado sin notificar. Asi
//namespace y bus siempre estan sincronizados.
//
//El VFS no habla directo con esta clase — habla con DeviceNamespace
//(IVirtualMount para "dev/") que orquesta directorios + concrete device
//lookup usando este manager como backend.
class DeviceManager : public IDeviceManagerPublic {
public:
    void initialize();

    //Two-mode: pre-arch.interrupt->initialize() no toma lock (boot single-
    //thread invariant). enableConcurrency() se llama desde kernel.cc post-IDT
    //ready — a partir de ahi el lock se toma. Mismo patron que
    //BitmapPageAllocator/Malloc/etc.
    void enableConcurrency();

    //Bus: subscribers reciben cada device registrado via onDevice().
    void subscribe(IDeviceSubscriber* s) override;

    //Punto unico de registro.
    void addDevice(IDevice* device) override;

    //Lookup por categoria + nombre canonico del device.
    IDevice* getDevice(const char* category, const char* device);

    //Fabrica el handle POSIX de un device via IProcessHandleProvider.
    IProcessHandleObject* createHandle(IDevice* device);

    //Directorios sinteticos — invocados por DeviceNamespace.
    IProcessHandleObject* openRootDirectory();
    IProcessHandleObject* openCategoryDirectory(const char* cat);
    //Sub-ruta del device: directorio con "info" si implementa IDeviceInfo.
    IProcessHandleObject* openDeviceDirectory(IDevice* device);
    //Handle del archivo info — null si el device no implementa IDeviceInfo.
    IProcessHandleObject* createInfoHandle(IDevice* device);

private:
    struct DeviceEntry {
        const char* className;
        const char* baseName;
        u32         index;
        IDevice*    device;
    };
    struct DeviceFamily {
        const char* className;
        const char* baseName;
        u32         nextIndex;
    };
    u32 allocateIndex(const char* className, const char* baseName);
    u32 allocateIndexLocked(const char* className, const char* baseName);   //precondicion: lock ya tomado

    //Listas y lock manual (two-mode). Cada metodo hace `if (_concurrent)
    //lock.lock() ... unlock()`. Ver DeviceManager::enableConcurrency y
    //Fase 2.7.4-fix.
    List<IDeviceSubscriber*> subscribers;
    List<DeviceEntry*>       devices;
    List<DeviceFamily*>      families;
    SpinlockIrq              lock;
    volatile bool            _concurrent;
};
