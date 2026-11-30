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

#ifndef IDEATAPIPROTOCOL_H
#define IDEATAPIPROTOCOL_H
#include "../../../defines/types.h"
#include "../../../core/device/block/BlockManager.h"
#include "../../../contracts/devices/IDeviceTimer.h"

class IdeChannel;

//Protocolo ATAPI (CD-ROM sobre bus IDE). Usa primitivas de IdeChannel para
//hablar con el hardware. Sync only por ahora — el path async es exclusivo de
//ATA. IDeviceTimer se inyecta via init() (instancia global, no constructible
//con args) — usado por readSector para polling con timeout.
class IdeAtapiProtocol {
public:
    IdeAtapiProtocol();
    void init(IDeviceTimer* timer) { this->timer = timer; }
    int readSector(IdeChannel *ch, u8 index, u32 block, u32 count, char *buffer);
private:
    IDeviceTimer* timer = 0;
    void initCommand(IdeChannel *ch, u8 index);
};

#endif
