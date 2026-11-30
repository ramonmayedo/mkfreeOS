#ifndef IDEBUSMASTER_H
#define IDEBUSMASTER_H
#include "../../../defines/types.h"

class IMemoryManagerPublic;

// Entrada PRDT (Physical Region Descriptor Table) — 8 bytes, alineada a 4 bytes
struct PrdEntry {
    u32 physAddr;
    u16 byteCount;  // 0 = 64 KB
    u16 flags;      // bit 15 = EOT (End Of Table)
};

// Registros BusMaster por canal (offset desde BAR4 base):
//   primario:   base + 0x00..0x07
//   secundario: base + 0x08..0x0F
//   BMCR   = +0x00 (u8):  bit0=Start, bit3=Read(disco→memoria)
//   BMSR   = +0x02 (u8):  bit2=IRQ, bit1=Error (write 1 to clear)
//   PRDTAR = +0x04 (u32): direccion fisica de la PRDT
class IdeBusMaster {
public:
    IdeBusMaster();
    //Recibe el memory manager publico por inyeccion — asigna PRDT + buffer DMA
    //sin depender del extern global kernelMemory.
    void initialize(u32 bar4base, IMemoryManagerPublic* mem);
    bool isAvailable() const { return base != 0; }

    void prepareRead(u8 chNum, u32 byteCount);
    void start(u8 chNum);
    void stop(u8 chNum);
    u8   readBmsr(u8 chNum);
    u8*  getVirtBuf(u8 chNum) { return virtBuf[chNum]; }

private:
    u32       base;
    PrdEntry* virtPrdt[2];
    u32       physPrdt[2];
    u8*       virtBuf[2];
    u32       physBuf[2];
    u32       chOff(u8 ch) { return ch * 8; }
};

#endif
