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

#ifndef ISOPARTITIONDRIVER_H
#define ISOPARTITIONDRIVER_H
#include "../../contracts/partition/IPartitionDriver.h"
//#include "IPartitionDriver.h"   // → contracts/partition/

//Driver de esquema ISO9660 (CDROM/DVD/.iso). Probe: "CD001" en el
//Primary Volume Descriptor (sector 16 de 2048B, offset 1-5) —
//puramente por contenido, sin discriminar por tipo de HW. Attach:
//crea una unica Partition sintetica que representa el volumen entero.
class IsoPartitionDriver : public IPartitionDriver {
public:
    bool probe (IBlockDevice *device) override;
    void attach(IBlockDevice *device, List<IPartitionBlock*> *partitions) override;
    int  getPriority() const override { return 20; }
};

#endif
