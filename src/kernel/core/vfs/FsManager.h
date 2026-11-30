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

#ifndef FSMANAGER_H
#define FSMANAGER_H
#include "../../contracts/partition/IPartitionEventListener.h"
//#include "../partition/IPartitionEventListener.h"   // → contracts/partition/
#include "../../contracts/filesystem/IFileSystemDriver.h"
//#include "IFileSystemDriver.h"   // → contracts/filesystem/
#include "../../libs/collections/List.h"

class PartitionManager;   //fwd

//Monta filesystems sobre particiones publicadas por PartitionManager.
//Implementa IPartitionEventListener: se registra en initialize() y recibe
//onPartitionAdded() por cada particion nueva. NO conoce Cfat ni Iso9660
//directamente — delega en IFileSystemDriver pluggables.
class FsManager : public IPartitionEventListener {
public:
    FsManager();

    //Guarda ref al partition manager y registra como listener.
    //Los drivers de FS deben añadirse con addDriver() antes de que
    //PartitionManager emita los primeros eventos (endInitialization).
    void initialize(PartitionManager *pm);

    //Registra un driver de filesystem.
    void addDriver(IFileSystemDriver *drv);

    //IPartitionEventListener — prueba cada driver y monta el primero que probe.
    void onPartitionAdded(IPartitionBlock *p) override;

private:
    List<IFileSystemDriver*> *drivers;
    PartitionManager         *partitionManager;
};

#endif
