#ifndef BUSMANAGER_H
#define BUSMANAGER_H
#include "../../libs/collections/List.h"
#include "../../contracts/managers/IDeviceSubscriber.h"

class IDevice;
class IBus;
class IDeviceManagerPublic;

//Subscriber del DeviceManager: filtra devices que implementan IBus (via
//queryInterface(IID_BUS)) y los agrupa. scanBuses() dispara scan(dm) en cada
//bus para que publiquen los devices que descubren. No conoce concretos —
//extensible a USB/MMIO/otros buses cuando esos aparezcan como devices en el
//DeviceManager. Simetria exacta con VideoManager (filtra IVideoDevice) e
//InputManager (filtra IInputDevice).
class BusManager : public IDeviceSubscriber {
public:
    void initialize(IDeviceManagerPublic* dm);   //guarda devMgr para re-pasarlo
    bool onDevice(IDevice* device, IDeviceManagerPublic* dm) override;
    void scanBuses();                             //bus->scan(devMgr) en cada uno
private:
    IDeviceManagerPublic* devMgr;
    List<IBus*>           buses;
};

#endif
