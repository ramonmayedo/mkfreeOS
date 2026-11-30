/*Copyright (C) 2019  Ramón Mayedo Morales (mkfreeos@gmail.com)

This program is free software: you can redistribute it and/or modify
it under the terms of the GNU General Public License as published by
the Free Software Foundation, either version 3 of the License, or
(at your option) any later version.

This program is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU General Public License for more details.

You should have received a copy of the GNU General Public License
along with this program.  If not, see <http://www.gnu.org/licenses/>
*/

#include "PartitionManager.h"
#include "../../contracts/devices/IBlockDevice.h"
//  #include "../../contracts/devices/deviceids.h"  // ya no se usa queryInterface aqui
//  #include "../../core/device/IDevice.h"    // migrado a IBlockDeviceSubscriber

PartitionManager::PartitionManager() : partitions(0), drivers(0), listeners(0) {}

void PartitionManager::initialize() {
    partitions = new List<IPartitionBlock*>;
    drivers    = new List<IPartitionDriver*>;
    listeners  = new List<IPartitionEventListener*>;
}

void PartitionManager::addEventListener(IPartitionEventListener *l) {
    if (l) listeners->add(l);
}

void PartitionManager::notifyPartitionAdded(IPartitionBlock *p) {
    for (int i = 0; i < listeners->count(); i++)
        listeners->getItem(i)->onPartitionAdded(p);
}

void PartitionManager::addDriver(IPartitionDriver *drv) {
    if (drv) drivers->add(drv);
}

void PartitionManager::scanDevice(IBlockDevice *device) {
    if (!device || !drivers) return;
    for (int j = 0; j < drivers->count(); j++) {
        IPartitionDriver *drv = drivers->getItem(j);
        if (drv->probe(device)) {
            int before = partitions->count();
            drv->attach(device, partitions);
            for (int k = before; k < partitions->count(); k++)
                notifyPartitionAdded(partitions->getItem(k));
            break;
        }
    }
}

//void PartitionManager::onEvent(const DeviceEvent& event) {  // migrado a onDevice()
//    if (event.type == DeviceEventType::Added)
//        scanDevice(event.device);
//}

//bool PartitionManager::onDevice(IDevice* device) {  // migrado a onBlockDevice()
//    IBlockDevice* block = (IBlockDevice*) device->queryInterface(IID_BLOCK);
//    if(!block) return false;
//    scanDevice(block);
//    return true;
//}

void PartitionManager::onBlockDevice(IBlockDevice* device) {
    scanDevice(device);  //device es BlockCacheDevice* con cache
}

