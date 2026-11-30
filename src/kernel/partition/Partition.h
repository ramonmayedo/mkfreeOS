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

#ifndef PARTITION_H
#define PARTITION_H
#include "../contracts/partition/IPartitionBlock.h"
//#include "../block/IBlockDevice.h"   // → core/block/
#include "../contracts/devices/IBlockDevice.h"

//Implementacion unica de `IPartitionBlock`. Compone `IBlockDevice *parent`
//+ `startLBA` para traducir I/O relativa-a-particion a I/O absoluta del
//dispositivo padre. Puramente logica — sin conocimiento del hardware
//subyacente, sin llamadas a cache. Toda la I/O delega en el parent.
class Partition : public IPartitionBlock {
public:
    Partition(IBlockDevice *aparent, u64 astartLBA, u64 asizeSectors, u8 apartitionType)
        : parent(aparent), startLBA(astartLBA),
          sizeSectors(asizeSectors), partitionType(apartitionType) {}

    int readBlock(u64 block, u32 count, char *buf) override {
        return parent->readBlock(startLBA + block, count, buf);
    }
    int writeBlock(u64 block, u32 count, char *buf) override {
        return parent->writeBlock(startLBA + block, count, buf);
    }
    u64 getSectorCount() override { return sizeSectors; }
    u32 getBlockSize()   override { return parent->getBlockSize(); }
    u8  getPartitionType() override { return partitionType; }

private:
    IBlockDevice *parent;
    u64 startLBA;
    u64 sizeSectors;
    u8  partitionType;
};

#endif
