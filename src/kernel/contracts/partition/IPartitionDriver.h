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

#ifndef IPARTITIONDRIVER_H
#define IPARTITIONDRIVER_H
//#include "../../storage/block/IBlockDevice.h"   // → core/block/
#include "../devices/IBlockDevice.h"
#include "../../libs/collections/List.h"
#include "IPartitionBlock.h"   //List<IPartitionBlock*> en attach

//Un IPartitionDriver sabe reconocer UN esquema de particion concreto
//(MBR, GPT, ISO9660, APM, ...). `PartitionManager` itera los drivers
//registrados: para cada IBlockDevice llama `probe`, y el primero que
//matchee gana y hace `attach` — publica sus Partition en la lista.
//
//Recibe `IBlockDevice*` (contrato operacional per-device) — el driver de
//particion necesita HACER read sector 0, no consultar metadata admin
//(id, driver, flags) que el manager mantiene en BlockDeviceInfo.
class IPartitionDriver {
public:
    virtual ~IPartitionDriver() {}
    //Retorna true si este driver reconoce el esquema de particion del
    //dispositivo. NO modifica `partitions`. Lee sectores del device
    //para buscar firmas / magic bytes.
    virtual bool probe (IBlockDevice *device) = 0;
    //Se llama solo despues de un `probe` exitoso. Crea IPartitionBlock*
    //por cada particion detectada y las añade a `partitions`.
    virtual void attach(IBlockDevice *device, List<IPartitionBlock*> *partitions) = 0;

    //Prioridad de probe: menor numero = se intenta antes.
    //El orden de registro en PartitionManager debe respetar esta prioridad.
    //Ejemplo: GPT=5, MBR=10, ISO=20.
    virtual int getPriority() const = 0;
};

#endif
