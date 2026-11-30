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

#include "IdeChannel.h"
#include "../../../core/score.h"
#include "../../../architecture/arch.h"
extern Arch  arch;
extern KernelCore core;

//======================== IdeSlot ==========================================

void IdeSlot::fillDeviceInfo(BlockDeviceInfo& info) {
    info.type       = type;
    info.blockSize  = (type == ATAPI_CDROM) ? 2048 : 512;
}

//======================== IdeChannel =======================================

IdeChannel::IdeChannel() : channelNum(0), activeProtocol(0) {
    port.regBase = 0; port.regControl = 0;
}

void IdeChannel::initialize(u32 regBase, u32 regControl, u8 chNum) {
    port.regBase    = regBase;
    port.regControl = regControl;
    channelNum      = chNum;
    activeProtocol  = 0;
}

u8 IdeChannel::getChannelNum() const {
    return channelNum;
}

DevicePort *IdeChannel::getPort() {
    return &port;
}

//---- Primitivas de bus IDE ------------------------------------------------

void IdeChannel::delay400ns() {
    for (int i = 0; i < 4; i++)
        arch.io->read8(port.regControl);
}

void IdeChannel::selectDevice(u8 index) {
    arch.io->write8(port.regBase + 0x06, 0xA0 | (index << 4));
    delay400ns();
}

u8 IdeChannel::readStatus() {
    return arch.io->read8(port.regBase + 0x07);
}

void IdeChannel::waitBsy() {
    while (readStatus() & 0x80);
}

void IdeChannel::waitDrq() {
    while (!(readStatus() & 0x08));
}

u8 IdeChannel::readReg(u32 offset) {
    return arch.io->read8(port.regBase + offset);
}

void IdeChannel::writeReg(u32 offset, u8 val) {
    arch.io->write8(port.regBase + offset, val);
}

u16 IdeChannel::readData() {
    return arch.io->read16(port.regBase);
}

void IdeChannel::writeData(u16 val) {
    arch.io->write16(port.regBase, val);
}

void IdeChannel::transferReadSector(char *buffer, u32 bytesPerSector) {
    arch.io->readWords(port.regBase, (u16*)buffer, bytesPerSector >> 1);
}

void IdeChannel::transferWriteSector(char *buffer, u32 bytesPerSector) {
    arch.io->writeWords(port.regBase, (const u16*)buffer, bytesPerSector >> 1);
}

void IdeChannel::resetBus() {
    arch.io->write8(port.regControl, 0x04);
    delay400ns();
    arch.io->write8(port.regControl, 0x0);
}

//---- Ownership del bus + dispatch de IRQ ----------------------------------

void IdeChannel::setActiveProtocol(IIdeProtocol *p) {
    activeProtocol = p;
}

IIdeProtocol *IdeChannel::getActiveProtocol() {
    return activeProtocol;
}

void IdeChannel::handleIRQ() {
    if (activeProtocol == 0) return;
    activeProtocol->onIrq(this);
}

//---- Probe ----------------------------------------------------------------

u8 IdeChannel::probeDevice(u8 devIndex) {
    resetBus();
    arch.io->write8(port.regBase + 0x06, 0xA0 | (devIndex << 4));
    delay400ns();
    arch.io->write8(port.regBase + 0x3, 0);
    arch.io->write8(port.regBase + 0x4, 0);
    arch.io->write8(port.regBase + 0x5, 0);
    arch.io->write8(port.regBase + 0x7, 0xEC);
    u8 existDevice = arch.io->read8(port.regBase + 0x07);
    if (existDevice == 0) return Unknown;
    arch.io->write8(port.regBase + 0x06, 0xA0 | (1 << devIndex));
    delay400ns();
    u8 cl = arch.io->read8(port.regBase + 0x04);
    u8 ch = arch.io->read8(port.regBase + 0x05);
    if (cl == 0x14 && ch == 0xEB) return ATAPI_CDROM;    //PATAPI
    if (cl == 0x69 && ch == 0x96) return ATAPI_CDROM;    //SATAPI
    if (cl == 0    && ch == 0)    return ATA_HDD;        //PATA
    if (cl == 0x3c && ch == 0xc3) return SATA_SSD;       //SATA
    return Unknown;
}

int IdeChannel::probe(IdeSlot *outSlots, int startId) {
    int n = 0;
    for (u8 idx = 0; idx < 2; idx++) {
        u8 type = probeDevice(idx);
        if (type == Unknown) continue;
        outSlots[n].id    = startId + n;
        outSlots[n].type  = (eBlockDeviceType) type;
        outSlots[n].port  = &port;
        outSlots[n].index = idx;
        outSlots[n].ch    = this;
        n++;
    }
    return n;
}
