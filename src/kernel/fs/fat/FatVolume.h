#pragma once
#include "FatTypes.h"
#include "../../contracts/partition/IPartitionBlock.h"
//#include "../../../contracts/filesystem/IFileSystem.h"   // → fs/fat/
#include "../../contracts/filesystem/IFileSystem.h"   //VolumeInfo, FileEntry

class KernelPagePool;

class FatVolume {
public:
    FatVolume(IPartitionBlock *p, KernelPagePool *pool);
    ~FatVolume();
    //Datos: cluster completo. `sectorFirstOfCluster` debe ser el primer sector del cluster.
    int  readCluster (u32 sectorFirstOfCluster, char *buf);
    int  writeCluster(u32 sectorFirstOfCluster, char *buf);
    //Metadata (tabla FAT): 1 sector.
    int  readSector  (u32 sector, char *buf);
    int  writeSector (u32 sector, char *buf);

    FatVolumeInfo    info;
    VolumeInfo       infoMedia;
    char            *ioBuf;         // reservado del pool en el constructor
private:
    IPartitionBlock *partition;
    KernelPagePool  *pool;          // NO owner — pertenece a Fat32
    u32              clusterPages;  // paginas efectivamente reservadas
};
