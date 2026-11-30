#pragma once
//#include "../../../contracts/filesystem/IFileSystemDriver.h"   // → fs/fat/
#include "../../contracts/filesystem/IFileSystemDriver.h"
//#include "../IFileSystemDriver.h"   // → contracts/filesystem/
#include "Fat32.h"
#include "FatTypes.h"

class FatDriver : public IFileSystemDriver {
public:
    bool         probe (IPartitionBlock *p) override { return p && p->getPartitionType() == FAT_32; }
    IFileSystem *mount (IPartitionBlock *p, IKernelServices *s) override { return new Fat32(p, s); }
};
