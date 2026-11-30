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

#ifndef MBRPARTITIONDRIVER_H
#define MBRPARTITIONDRIVER_H
#include "../../contracts/partition/IPartitionDriver.h"
//#include "IPartitionDriver.h"   // → contracts/partition/

//Driver de esquema MBR (Master Boot Record). Probe: firma 0x55AA en
//los ultimos 2 bytes del sector 0 — puramente por contenido, sin
//discriminar por tipo de HW (MBR puede vivir en ATA, SATA, USB, NVMe,
//imagenes .img, etc.). Attach: parsea las 4 entradas primarias del MBR
//y crea Partition por cada slot ocupado.
class MbrPartitionDriver : public IPartitionDriver {
public:
    bool probe (IBlockDevice *device) override;
    void attach(IBlockDevice *device, List<IPartitionBlock*> *partitions) override;
    int  getPriority() const override { return 10; }
};

#endif
