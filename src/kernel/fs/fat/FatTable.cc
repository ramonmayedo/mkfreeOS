#include "FatTable.h"

FatTable::FatTable(FatVolume *v) : vol(v) {}

u32 FatTable::clusterToSector(u32 cluster) const {
    return (cluster - 2) * vol->info.sectorsPerCluster + vol->info.dataStart;
}

u32 FatTable::entryFatSector(u32 *outIdx, u32 cluster) {
    u32 eps = vol->info.bytesPerSector / 4;
    *outIdx  = cluster % eps;
    return vol->info.fatStart + cluster / eps;
}

u32 FatTable::nextCluster(u32 cluster) {
    //Scratch local por llamada. FatTable no tiene state mutable entre calls;
    //el buf viejo compartido serializaba threads implicitamente y se pisaba
    //bajo concurrencia. 512B stack — cheap.
    char buf[512];
    u32 idx;
    u32 sector = entryFatSector(&idx, cluster);
    vol->readSector(sector, buf);
    u32 *fat = (u32*) buf;
    u32 next = fat[idx] & 0x0FFFFFFF;
    if (next >= USED_S && next <= USED_F) return next;
    return 0;
}

u32 FatTable::nextChainDir(u32 *chain) {
    u32 next = nextCluster(*chain);
    if (!next) return 0;
    *chain = next;
    return clusterToSector(next);
}
