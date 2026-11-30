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

#include "IsoPartitionDriver.h"
#include "../Partition.h"
//#include "../filesystem/iso9660/Iso9660Types.h"   // → fs/iso9660/
#include "../../fs/iso9660/Iso9660Types.h"   //ISO9660 = 0x91

//ISO9660 probe/attach son PURAMENTE por contenido — no discriminan tipo
//de HW. La firma "CD001" en el sector 16 (Primary Volume Descriptor)
//basta, independientemente de si es CDROM, HDD o imagen .iso.

bool IsoPartitionDriver::probe(IBlockDevice *device) {
    if (!device) return false;
    char buf[2048];
    device->readBlock(16, 1, buf);
    //ISO9660 Primary Volume Descriptor: byte 0 = type descriptor,
    //bytes 1-5 = "CD001", byte 6 = version.
    return buf[1] == 'C' && buf[2] == 'D' && buf[3] == '0' && buf[4] == '0' && buf[5] == '1';
}

void IsoPartitionDriver::attach(IBlockDevice *device, List<IPartitionBlock*> *partitions) {
    if (!device || !partitions) return;
    //Volumen entero = una "particion" logica ISO9660 con startLBA=0.
    partitions->add(new Partition(device, 0, 0, ISO9660));
}
