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

#ifndef PARTITIONMANAGER_H
#define PARTITIONMANAGER_H
#include "../../contracts/partition/IPartitionBlock.h"
#include "../../contracts/partition/IPartitionDriver.h"
//#include "IPartitionDriver.h"   // → contracts/partition/
#include "../../contracts/partition/IPartitionEventListener.h"
//#include "IPartitionEventListener.h"   // → contracts/partition/
#include "../../libs/collections/List.h"
#include "../device/block/IBlockDeviceSubscriber.h"

class IBlockDevice;          //fwd

//Descubre y representa particiones logicas sobre los BlockDevices que
//publica el `BlockManager`. NO monta filesystems (eso es de `FsManager`).
//NO conoce esquemas de particion — delega a `IPartitionDriver` pluggables
//(MBR, ISO9660, GPT en el futuro).
//
//Se suscribe al BlockManager (no al bus global) para recibir BlockCacheDevice*
//ya envueltos con cache. Asi probe/attach y toda lectura del FS pasan por
//la cache de BlockManager.
class PartitionManager : public IBlockDeviceSubscriber {
public:
    PartitionManager();

    void initialize();

    //Registra un IPartitionDriver.
    void addDriver(IPartitionDriver *drv);

    //Registra un listener de eventos de particion (e.g. FsManager).
    void addEventListener(IPartitionEventListener *l);

    //IBlockDeviceSubscriber — recibe BlockCacheDevice* (con cache) de BlockManager.
    void onBlockDevice(IBlockDevice* device) override;

    //  bool onDevice(IDevice* device) override;  // migrado a onBlockDevice()
    //  void onEvent(const DeviceEvent& event) override;  // migrado a onDevice()

private:
    //Intenta hacer probe+attach sobre un device; notifica por cada particion nueva.
    void scanDevice(IBlockDevice *device);
    void notifyPartitionAdded(IPartitionBlock *p);

    List<IPartitionBlock*>         *partitions;
    List<IPartitionDriver*>        *drivers;
    List<IPartitionEventListener*> *listeners;
};

#endif
