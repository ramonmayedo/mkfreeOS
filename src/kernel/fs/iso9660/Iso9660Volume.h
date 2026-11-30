#pragma once
#include "Iso9660Types.h"
#include "../../contracts/partition/IPartitionBlock.h"
//#include "../../../libs/string/kstring.h"   // → fs/iso9660/
#include "../../libs/string/kstring.h"
//#include "../../../contracts/filesystem/IFileSystem.h"   // → fs/iso9660/
#include "../../contracts/filesystem/IFileSystem.h"   //VolumeInfo, FileEntry

class Iso9660Volume {
public:
    Iso9660Volume(IPartitionBlock *p);
    int readBlock(u32 lba, char *buf, int n);
    u32 blockSize() const;

    Iso9660Descriptor descriptor;
    VolumeInfo         infoMedia;
private:
    IPartitionBlock *partition;
};
