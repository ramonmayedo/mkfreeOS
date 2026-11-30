#pragma once
#include "IPartitionBlock.h"

class IPartitionEventListener {
public:
    virtual ~IPartitionEventListener() {}
    virtual void onPartitionAdded(IPartitionBlock *p) = 0;
};
