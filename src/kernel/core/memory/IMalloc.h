#ifndef IMALLOC_H
#define IMALLOC_H

#include "../../defines/types.h"

class MemoryPool;

class IMalloc {
public:
    virtual ~IMalloc() {}
    virtual void  initialize(MemoryPool* pool) = 0;
    virtual void* malloc(u32 size) = 0;
    virtual void  free(void* ptr)  = 0;
};

#endif
