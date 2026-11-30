#include "FatAllocator.h"

FatAllocator::FatAllocator(FatVolume *v, FatTable *t) : vol(v), table(t) {}

u32 FatAllocator::alloc(u32 endValue) {
    char buf[512];                                       //scratch local per-call
    u32  sector  = vol->info.fatStart;
    u32  eps     = vol->info.bytesPerSector / 4;
    u32 *fat     = (u32*) buf;
    int  rSect   = 0, idx = 2;   // clusters 0 y 1 son reservados en FAT32
    vol->readSector(sector, buf);
    while (1) {
        if (fat[idx] == 0) {
            fat[idx] = endValue;
            vol->writeSector(sector + rSect, buf);
            return idx + eps * rSect;
        }
        idx++;
        if (idx == (int) eps) {
            rSect++;
            if ((u32) rSect == vol->info.fatSize) return 0;
            vol->readSector(sector + rSect, buf);
            idx = 0;
        }
    }
}

u32 FatAllocator::extend(u32 *chain) {
    u32 next = table->nextCluster(*chain);
    if (next == 0) {
        char buf[512];                                   //scratch local per-call
        u32 idx;
        u32 entrySector = table->entryFatSector(&idx, *chain);
        next = alloc(END_CHAIN_F);
        if (!next) return 0;
        vol->readSector(entrySector, buf);
        ((u32*) buf)[idx] = next;
        vol->writeSector(entrySector, buf);
    }
    *chain = next;
    return table->clusterToSector(next);
}

u32 FatAllocator::clearCluster(u32 cluster) {
    char buf[512] = {0};                                 //scratch local per-call
    u32 sector = table->clusterToSector(cluster);
    for (u32 i = 0; i < vol->info.sectorsPerCluster; i++)
        vol->writeSector(sector + i, buf);
    return sector;
}
