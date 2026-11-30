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

#ifndef IDECHANNEL_H
#define IDECHANNEL_H
#include "../../../defines/types.h"
//#include "../../../storage/block/BlockManager.h"   // → core/block/
#include "../../../core/device/block/BlockManager.h"

struct BlockCallback {
    u64 externalId;
    void (*Completed)(u64 externalId, int status, u32 transferred, char *buffer);
};

class IdeChannel;

//Contrato para drivers de protocolo (ATA, ATAPI) que corren sobre el bus IDE.
//El canal notifica IRQ al protocolo activo — no conoce las clases concretas.
class IIdeProtocol {
public:
    virtual ~IIdeProtocol() {}
    virtual void onIrq(IdeChannel *ch) = 0;
};

struct IdeSlot {
    int id;                    //== internalDeviceId
    eBlockDeviceType type;
    DevicePort *port;
    u8 index;
    IdeChannel *ch;
    void fillDeviceInfo(BlockDeviceInfo& info);
};

//Un canal IDE fisico (bus). Expone primitivas de puerto para uso de drivers de
//protocolo. No conoce ATA/ATAPI. El driver que va a usar el canal se registra
//via setActiveProtocol y recibe onIrq cuando llega la interrupcion.
class IdeChannel {
public:
    IdeChannel();
    void initialize(u32 regBase, u32 regControl, u8 channelNum);
    int  probe(IdeSlot *outSlots, int startId);

    //---- Primitivas de bus ----
    void selectDevice(u8 index);
    void waitBsy();
    void waitDrq();
    u8   readStatus();
    u8   readReg(u32 offset);
    void writeReg(u32 offset, u8 val);
    u16  readData();
    void writeData(u16 val);
    void transferReadSector (char *buffer, u32 bytesPerSector);
    void transferWriteSector(char *buffer, u32 bytesPerSector);
    void delay400ns();
    DevicePort *getPort();
    u8   getChannelNum() const;

    //---- Ownership del bus + dispatch de IRQ ----
    void setActiveProtocol(IIdeProtocol *p);
    IIdeProtocol *getActiveProtocol();
    void handleIRQ();

private:
    DevicePort port;
    u8 channelNum;
    IIdeProtocol *activeProtocol;
    u8   probeDevice(u8 devIndex);
    void resetBus();
};

#endif
