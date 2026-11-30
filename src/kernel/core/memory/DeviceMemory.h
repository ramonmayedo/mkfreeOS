#ifndef DEVICEMEMORY_H
#define DEVICEMEMORY_H

#include "../../defines/types.h"

class MmioPool;

class DeviceMemory {
public:
    DeviceMemory(MmioPool* pool,
                  u32 physicalAddress,
                  u32 sizeBytes,
                  const char* name = nullptr);

    bool map();
    void unmap();

    u32         virtualAddress()  const { return virtStart; }
    u32         physicalAddress() const { return physStart; }
    u32         size()            const { return sizeBytes; }
    const char* name()            const { return name_ ? name_ : ""; }

private:
    MmioPool*   pool;
    u32         physStart;
    u32         virtStart;
    u32         sizeBytes;
    u32         pages;
    const char* name_;
};

#endif
