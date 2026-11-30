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

#ifndef IDEATAPROTOCOL_H
#define IDEATAPROTOCOL_H
#include "../../../defines/types.h"
#include "../../../core/device/block/BlockManager.h"
#include "../../../core/sync/Mutex.h"
#include "../../../core/sync/Spinlock.h"
#include "../../../libs/collections/IntrusiveList.h"
#include "IdeChannel.h"

class IdeBusMaster;

//Protocolo ATA (HDD/SSD sobre bus IDE). Usa primitivas de IdeChannel para
//hablar con el hardware. Implementa IIdeProtocol para recibir el dispatch del
//IRQ desde el canal. Mantiene cola async por canal.
class IdeAtaProtocol : public IIdeProtocol {
public:
    IdeAtaProtocol();
    //Init post-Malloc — el Mutex necesita heap para allocar su waitQueue.
    //Debe llamarse desde installPlatformDevices() antes del primer uso.
    void init();
    void setBusMaster(IdeBusMaster* abm) { bm = abm; }
    //Sync (polling) — bloquea al caller.
    int readSync (IdeChannel *ch, u8 index, u32 block, u32 count, char *buffer);
    int writeSync(IdeChannel *ch, u8 index, u32 block, u32 count, char *buffer);
    //Async — encola en el canal y retorna reqId. onIrq procesa por sector.
    u64 submitRead (IdeChannel *ch, u8 index, u32 block, u32 count, char *buffer, BlockCallback cb);
    u64 submitWrite(IdeChannel *ch, u8 index, u32 block, u32 count, char *buffer, BlockCallback cb);
    void onIrq(IdeChannel *ch) override;
private:
    IdeBusMaster* bm;
    static const u32 MAX_DMA_SECTORS = 128;

    struct AtaReq {
        u8   index;
        u32  block;
        u32  sectorCount;
        char *buffer;
        u32  sectorsDone;
        u8   type;
        u64  reqId;
        BlockCallback cb;
        bool useDma;
        //Nodo embebido para queue[chNum] — evita new/delete de Node al
        //enlazar/desenlazar, requisito para no tocar heap.lock dentro de
        //queueLock (SpinlockIrq).
        IntrusiveNode<AtaReq> qnode;
    };
    //Wrapper para inicializar el array de IntrusiveList: el ctor requiere el
    //miembro-puntero &AtaReq::qnode y no acepta default-init. Con la wrapper,
    //queue[i].list expone el API normal.
    struct QueueSlot {
        IntrusiveList<AtaReq> list;
        QueueSlot() : list(&AtaReq::qnode) {}
    };
    static const int MAX_CHANNELS = 2;
    AtaReq *current[MAX_CHANNELS];
    QueueSlot queue[MAX_CHANNELS];
    u64     nextReqId;
    //syncLock: sleeping Mutex — serializa readSync/writeSync (bursts PIO largos)
    //sin bloquear IRQs. queueLock: SpinlockIrq — protege current[]/queue[]/nextReqId
    //entre submit (syscall ctx) y onIrq (IRQ ctx).
    Mutex        syncLock [MAX_CHANNELS];
    SpinlockIrq  queueLock[MAX_CHANNELS];
    u64  submit(IdeChannel *ch, u8 index, u8 type, u32 block, u32 count, char *buf, BlockCallback cb);
    void startOn(IdeChannel *ch);
    void issueCmd(IdeChannel *ch, u8 index, u32 block, u32 count, u8 opcode);
};

#endif
