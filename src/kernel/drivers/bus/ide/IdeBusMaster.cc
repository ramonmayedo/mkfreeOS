#include "IdeBusMaster.h"
#include "../../../contracts/managers/IMemoryManagerPublic.h"
#include "../../../architecture/arch.h"

extern Arch arch;

IdeBusMaster::IdeBusMaster() : base(0) {
    for (int i = 0; i < 2; i++) {
        virtPrdt[i] = nullptr; physPrdt[i] = 0;
        virtBuf[i]  = nullptr; physBuf[i]  = 0;
    }
}

void IdeBusMaster::initialize(u32 bar4base, IMemoryManagerPublic* mem) {
    if (!bar4base || !mem) return;
    base = bar4base;
    for (u8 i = 0; i < 2; i++) {
        u32 pp = 0, pb = 0;
        virtPrdt[i] = (PrdEntry*) mem->allocateDma("ide-prdt", 1,  &pp);
        virtBuf[i]  =             mem->allocateDma("ide-buf",  16, &pb);
        physPrdt[i] = pp;
        physBuf[i]  = pb;
    }
}

void IdeBusMaster::prepareRead(u8 chNum, u32 byteCount) {
    u32 off = chOff(chNum);
    virtPrdt[chNum][0] = { physBuf[chNum], (u16) byteCount, 0x8000 };
    arch.io->write32(base + off + 0x04, physPrdt[chNum]);
    arch.io->write8 (base + off + 0x00, 0x08);   // BMCR: direccion=read, stop
    arch.io->write8 (base + off + 0x02, 0x06);   // limpiar IRQ + error en BMSR
}

void IdeBusMaster::start(u8 chNum) {
    u32 off = chOff(chNum);
    u8 bmcr = arch.io->read8(base + off + 0x00);
    arch.io->write8(base + off + 0x00, bmcr | 0x01);
}

void IdeBusMaster::stop(u8 chNum) {
    u32 off = chOff(chNum);
    u8 bmcr = arch.io->read8(base + off + 0x00);
    arch.io->write8(base + off + 0x00, bmcr & ~(u8)0x01);
    arch.io->write8(base + off + 0x02, 0x06);
}

u8 IdeBusMaster::readBmsr(u8 chNum) {
    return arch.io->read8(base + chOff(chNum) + 0x02);
}
