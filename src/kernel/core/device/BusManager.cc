#include "BusManager.h"
#include "../../contracts/buses/IBus.h"
#include "../../contracts/devices/IDevice.h"
#include "../../contracts/managers/IDeviceManagerPublic.h"
#include "../../contracts/devices/deviceids.h"

void BusManager::initialize(IDeviceManagerPublic* dm) {
    devMgr = dm;
    buses.initialize();
}

bool BusManager::onDevice(IDevice* device, IDeviceManagerPublic* dm) {
    (void) dm;   //BusManager scanea diferido con su propio devMgr (initialize).
    IBus* bus = (IBus*) device->queryInterface(IID_BUS);
    if (!bus) return false;
    buses.add(bus);
    return true;
}

void BusManager::scanBuses() {
    for (int i = 0; i < buses.count(); i++)
        buses.getItem(i)->scan(devMgr);
}
