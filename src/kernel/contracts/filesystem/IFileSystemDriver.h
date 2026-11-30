#pragma once
#include "../partition/IPartitionBlock.h"
#include "IFileSystem.h"
#include "IKernelServices.h"

class IFileSystemDriver {
public:
    virtual ~IFileSystemDriver() {}
    virtual bool         probe (IPartitionBlock *partition) = 0;
    virtual IFileSystem *mount (IPartitionBlock *partition, IKernelServices *services) = 0;
};
