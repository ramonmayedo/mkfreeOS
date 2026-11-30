#include "FatVolume.h"
//#include "../../../libs/string/kstring.h"   // → fs/fat/
#include "../../libs/string/kstring.h"
#include "../../core/memory/KernelPagePool.h"
#include "../../core/memory/VmConstants.h"

FatVolume::FatVolume(IPartitionBlock *p, KernelPagePool *apool)
    : ioBuf(nullptr), partition(p), pool(apool), clusterPages(0) {
    char boot[512];
    if (!p->readBlock(0, 1, boot))
        return;
    FatFormat32 *f = (FatFormat32*) boot;
    KString string;

    string.strCopy(infoMedia.labelVolume, (char*) f->volumeLabel,  sizeof(f->volumeLabel));
    string.strCopy(infoMedia.labelType,   (char*) f->fatTypeLabel, sizeof(f->fatTypeLabel));
    string.strCopy(infoMedia.labelOem,    (char*) f->oemNamelabel, sizeof(f->oemNamelabel));

    info.bytesPerSector    = f->bytesXSector;
    info.sectorsPerCluster = f->sectorsXCluster;
    info.fatStart          = f->reservedSectorCount;
    info.fatSize           = f->tableSize32;
    info.rootCluster       = f->rootCluster;
    info.dataStart         = info.fatStart + (u32)f->numbFat * info.fatSize;

    infoMedia.size = (u32)f->totalSectors32 * info.bytesPerSector;

    //Reserva ioBuf del pool con las paginas justas para el cluster real.
    u32 clusterBytes = info.bytesPerSector * info.sectorsPerCluster;
    clusterPages     = (clusterBytes + VM_PAGE_SIZE - 1) / VM_PAGE_SIZE;
    ioBuf            = (char*) pool->allocatePages(clusterPages);
}

FatVolume::~FatVolume() {
    if (ioBuf) pool->freePages((u8*)ioBuf, clusterPages);
}

int FatVolume::readCluster(u32 sectorFirstOfCluster, char *buf) {
    return partition->readBlock(sectorFirstOfCluster, info.sectorsPerCluster, buf);
}

int FatVolume::writeCluster(u32 sectorFirstOfCluster, char *buf) {
    return partition->writeBlock(sectorFirstOfCluster, info.sectorsPerCluster, buf);
}

int FatVolume::readSector(u32 sector, char *buf) {
    return partition->readBlock(sector, 1, buf);
}

int FatVolume::writeSector(u32 sector, char *buf) {
    return partition->writeBlock(sector, 1, buf);
}
