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

#include "IdeAtaProtocol.h"
#include "IdeBusMaster.h"
#include "../../../core/sync/LockGuard.h"

//OJO: este ctor corre como constructor global estatico (ver
//installPlatformDevices.cc — `IdeAtaProtocol ataProtocol;`), ANTES de que
//Malloc este disponible. Nada de heap aqui: el init pesado (Mutex::initialize
//que allocae waitQueue) vive en init(), invocado desde installPlatformDevices.
IdeAtaProtocol::IdeAtaProtocol() : bm(nullptr), nextReqId(1) {
    for (int i = 0; i < MAX_CHANNELS; i++) {
        current[i] = 0;
        //queue[i] (QueueSlot) se auto-inicializa via ctor default (bind del
        //miembro-puntero &AtaReq::qnode) — cero heap.
        //SpinlockIrq queueLock[] tampoco requiere init.
    }
}

void IdeAtaProtocol::init() {
    for (int i = 0; i < MAX_CHANNELS; i++) {
        syncLock[i].initialize();   //allocaewaitQueue — requiere Malloc listo
    }
}

void IdeAtaProtocol::issueCmd(IdeChannel *ch, u8 index, u32 block, u32 count, u8 opcode) {
    ch->waitBsy();
    ch->selectDevice(index);
    ch->writeReg(0x1, 0x0);
    ch->writeReg(0x2, (u8) count);
    ch->writeReg(0x3, (u8) block);
    ch->writeReg(0x4, (u8)(block >> 8));
    ch->writeReg(0x5, (u8)(block >> 16));
    u8 mask = (u8)((block & 0x0F000000) >> 24) | (index << 4) | 0xE0;
    ch->writeReg(0x6, mask);
    ch->writeReg(0x7, opcode);
}

//readSync/writeSync ejecutan bursts PIO largos (issueCmd + waitBsy + waitDrq +
//transferXxxSector) sobre los puertos compartidos del canal. Sin serializacion,
//dos threads en execv concurrente interleavean issueCmd/read → HW recibe
//comandos superpuestos y el data reg entrega bytes mezclados.
//syncLock (Mutex sleep) da al canal un unico dueño por operacion; suelta al
//salir sin retener IRQs (a diferencia de un spinlock, que congelaria mouse/kb).
int IdeAtaProtocol::readSync(IdeChannel *ch, u8 index, u32 block, u32 count, char *buffer) {
    LockGuard<Mutex> g(&syncLock[ch->getChannelNum()]);
    for (u32 s = 0; s < count; s++) {
        issueCmd(ch, index, block + s, 1, 0x20);
        ch->waitBsy();
        ch->waitDrq();
        ch->transferReadSector(buffer, 512);
        buffer += 512;
    }
    return count;
}

int IdeAtaProtocol::writeSync(IdeChannel *ch, u8 index, u32 block, u32 count, char *buffer) {
    LockGuard<Mutex> g(&syncLock[ch->getChannelNum()]);
    for (u32 s = 0; s < count; s++) {
        issueCmd(ch, index, block + s, 1, 0x30);
        ch->waitBsy();
        ch->waitDrq();
        ch->transferWriteSector(buffer, 512);
        buffer += 512;
    }
    return count;
}

void IdeAtaProtocol::startOn(IdeChannel *ch) {
    AtaReq *req = current[ch->getChannelNum()];
    if (req == 0) return;
    u8 chNum = ch->getChannelNum();
    if (req->useDma) {
        bm->prepareRead(chNum, req->sectorCount * 512);
        issueCmd(ch, req->index, req->block, req->sectorCount, 0xC8);
        bm->start(chNum);
    } else {
        u8 opcode = (req->type == DISK_REQUEST_WRITE) ? 0x30 : 0x20;
        issueCmd(ch, req->index, req->block, req->sectorCount, opcode);
    }
}

u64 IdeAtaProtocol::submit(IdeChannel *ch, u8 index, u8 type, u32 block, u32 count, char *buf, BlockCallback cb) {
    //new fuera del queueLock — heap.lock nunca se anida con queueLock.
    AtaReq *req = new AtaReq;
    req->index       = index;
    req->block       = block;
    req->sectorCount = count;
    req->buffer      = buf;
    req->sectorsDone = 0;
    req->type        = type;
    req->cb          = cb;
    req->useDma = bm && bm->isAvailable() && type == DISK_REQUEST_READ && count <= MAX_DMA_SECTORS;
    u8 chNum = ch->getChannelNum();
    u64 assignedId;
    {
        //queueLock cubre nextReqId++, decision current==0 vs enqueue, y el
        //switch de current[]. IntrusiveList::pushBack no toca heap.
        LockGuard<SpinlockIrq> g(&queueLock[chNum]);
        assignedId = nextReqId++;
        req->reqId = assignedId;
        if (current[chNum] == 0) {
            current[chNum] = req;
            ch->setActiveProtocol(this);
            startOn(ch);
        } else {
            queue[chNum].list.pushBack(req);
        }
    }
    return assignedId;
}

u64 IdeAtaProtocol::submitRead(IdeChannel *ch, u8 index, u32 block, u32 count, char *buf, BlockCallback cb) {
    return submit(ch, index, DISK_REQUEST_READ, block, count, buf, cb);
}

u64 IdeAtaProtocol::submitWrite(IdeChannel *ch, u8 index, u32 block, u32 count, char *buf, BlockCallback cb) {
    return submit(ch, index, DISK_REQUEST_WRITE, block, count, buf, cb);
}

void IdeAtaProtocol::onIrq(IdeChannel *ch) {
    u8 chNum = ch->getChannelNum();
    //Capturamos cb + transferred + completedReq DENTRO del lock, y hacemos
    //el trabajo pesado (delete + callback) FUERA para no anidar heap.lock
    //ni permitir reentrada del callback sobre queueLock.
    BlockCallback cb = {0, 0};
    u32 transferred = 0;
    AtaReq *completedReq = 0;

    {
        LockGuard<SpinlockIrq> g(&queueLock[chNum]);
        AtaReq *req = current[chNum];
        if (req == 0) return;

        if (req->useDma) {
            bm->stop(chNum);
            ch->readStatus();
            transferred = req->sectorCount * 512;
            u32* dst32 = (u32*) req->buffer;
            u32* src32 = (u32*) bm->getVirtBuf(chNum);
            for (u32 i = 0; i < transferred >> 2; i++) dst32[i] = src32[i];
            cb = req->cb;
            completedReq = req;
            current[chNum] = queue[chNum].list.popFront();   //null si vacia
            if (current[chNum]) startOn(ch);
            else                ch->setActiveProtocol(0);
        } else {
            if (!(ch->readStatus() & 0x08)) return;
            ch->transferReadSector(req->buffer, 512);
            req->buffer += 512;
            req->sectorsDone++;
            if (req->sectorsDone < req->sectorCount) return;
            transferred = req->sectorCount * 512;
            cb = req->cb;
            completedReq = req;
            current[chNum] = queue[chNum].list.popFront();
            if (current[chNum]) startOn(ch);
            else                ch->setActiveProtocol(0);
        }
    }

    delete completedReq;                        //heap.lock: fuera de queueLock
    if (cb.Completed) cb.Completed(cb.externalId, 0, transferred, 0);
}
