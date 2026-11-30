#pragma once
//#include "../../../contracts/filesystem/IFileSystemDriver.h"   // → fs/iso9660/
#include "../../contracts/filesystem/IFileSystemDriver.h"
//#include "../IFileSystemDriver.h"   // → contracts/filesystem/
#include "Iso9660.h"
#include "Iso9660Types.h"

class Iso9660Driver : public IFileSystemDriver {
public:
    bool         probe (IPartitionBlock *p) override { return p && p->getPartitionType() == ISO9660; }
    IFileSystem *mount (IPartitionBlock *p, IKernelServices *) override { return new Iso9660(p); }
};
