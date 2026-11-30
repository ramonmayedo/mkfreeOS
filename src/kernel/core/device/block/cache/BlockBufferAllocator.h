#pragma once
#include "IBlockBufferAllocator.h"

class KernelPagePool;

#define MAX_BLOCK_SLAB   4096
#define BUFFER_FLAG_USED 0x1
#define BUFFER_SLOT_BITS 4

struct BlockSlab {
    void* page;
    u32   blockSize;
    u32   usedMask;
    u8    slots;
    u8    freeCount;
};

struct LabStats {
    u32 pagesReserved;
    u32 pagesActive;
    u32 slotsTotal;
    u32 slotsUsed;
};

class BlockBufferAllocator : public IBlockBufferAllocator {
public:
    void      initialize();
    u32       allocate(u32 size)    override;
    void      release(u32 bufferId) override;
    void*     get(u32 bufferId)     override;
    LabStats getStats() const;
private:
    BlockSlab        slabs[MAX_BLOCK_SLAB];
    KernelPagePool* pool;

    static u32 normalizeSize(u32 size);
    static u8  findFreeSlot(u32 usedMask, u8 slots);
};
