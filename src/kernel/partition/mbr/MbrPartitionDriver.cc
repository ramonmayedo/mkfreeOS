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

#include "MbrPartitionDriver.h"
#include "../Partition.h"
#include "../disk.h"

//MBR probe/attach son PURAMENTE por contenido — no discriminan tipo de HW.
//La firma 0x55AA en sector 0 basta para reconocer un disco con MBR,
//independientemente de si es ATA, SATA, USB, NVMe o una imagen .img.

bool MbrPartitionDriver::probe(IBlockDevice *device) {
    if (!device) return false;
    char buf[512];
    device->readBlock(0, 1, buf);
    return (u8) buf[510] == 0x55 && (u8) buf[511] == 0xAA;
}

void MbrPartitionDriver::attach(IBlockDevice *device, List<IPartitionBlock*> *partitions) {
    if (!device || !partitions) return;
    char buf[512];
    device->readBlock(0, 1, buf);
    for (int i = 0; i < 4; i++) {
        PartitionEntry *p = (PartitionEntry*) (buf + PARTITIONBASE + i * 16);
        if (p->sizePartiton == 0) continue;   //slot vacio
        partitions->add(new Partition(device,
                                        p->startLBA, p->sizePartiton,
                                        p->typePartition));
    }
}
