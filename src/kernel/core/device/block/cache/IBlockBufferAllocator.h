#pragma once
#include "../../../../defines/types.h"

class IBlockBufferAllocator {
public:
    virtual ~IBlockBufferAllocator() = default;
    virtual u32   allocate(u32 size)    = 0;
    virtual void  release(u32 bufferId) = 0;
    virtual void* get(u32 bufferId)     = 0;
};
