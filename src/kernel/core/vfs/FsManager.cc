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

#include "FsManager.h"
//#include "../partition/PartitionManager.h"   // → core/vfs/
#include "PartitionManager.h"
#include "VirtualFileSystem.h"
#include "../../core/score.h"

extern KernelCore core;

FsManager::FsManager() : drivers(0), partitionManager(0) {}

void FsManager::initialize(PartitionManager *pm) {
    drivers          = new List<IFileSystemDriver*>;
    partitionManager = pm;
    if (pm) pm->addEventListener(this);
}

void FsManager::addDriver(IFileSystemDriver *drv) {
    if (drv) drivers->add(drv);
}

void FsManager::onPartitionAdded(IPartitionBlock *p) {
    if (!p || !drivers) return;
    for (int i = 0; i < drivers->count(); i++) {
        IFileSystemDriver *drv = drivers->getItem(i);
        if (drv->probe(p)) {
            IFileSystem *fs = drv->mount(p, &core.kernelServices);
            if (fs) core.volumeManager.mount(fs);
            return;
        }
    }
}
