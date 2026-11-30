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

#include "IdeAtapiProtocol.h"
#include "IdeChannel.h"

IdeAtapiProtocol::IdeAtapiProtocol() {
}

void IdeAtapiProtocol::initCommand(IdeChannel *ch, u8 index) {
    ch->waitBsy();
    u8 mask = (u8) (index & (1 << 4));
    ch->writeReg(0x6, mask);
    ch->delay400ns();
    ch->writeReg(0x1, 0x0);
    ch->writeReg(0x4, (u8) (2048 & 0xFF));
    ch->writeReg(0x5, (u8) (2048 >> 8));
}

int IdeAtapiProtocol::readSector(IdeChannel *ch, u8 index, u32 block, u32 count, char *buffer) {
    //Bloque de Comando SCSI 0xA8 = READ(12) para CD
    u8 readCmd[12] = {0xA8, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0};
    initCommand(ch, index);
    ch->waitBsy();
    ch->writeReg(0x7, 0xA0);
    int status = ch->readStatus() & 0x1;
    while ((status = ch->readStatus()) & 0x80);
    while (!((status = ch->readStatus()) & 0x08) && !(status & 0x1));
    if (status & 0x1) return 0;

    readCmd[9] = 1;
    readCmd[2] = u8((block >> 24) & 0xFF);
    readCmd[3] = u8((block >> 16) & 0xFF);
    readCmd[4] = u8((block >> 8) & 0xFF);
    readCmd[5] = u8(block & 0xFF);

    u16 *val = (u16*) &readCmd;
    for (int i = 0; i < 6; i++) ch->writeData(val[i]);

    while (ch->readStatus() & 0x80);

    u64 start = timer->getTicks();
    while (!(ch->readStatus() & 0x08) && !timer->expired(start, 1));
    if (timer->expired(start, 1)) return 0;

    int size = (int(ch->readReg(0x5) << 8) | int(ch->readReg(0x4)));
    if (size != 2048) return 0;

    ch->transferReadSector(buffer, (u32) size);
    return count;
}
