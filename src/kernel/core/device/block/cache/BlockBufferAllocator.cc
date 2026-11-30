#include "BlockBufferAllocator.h"
#include "../../../../core/memory/KernelMemoryManager.h"
#include "../../../../core/memory/KernelPagePool.h"

u32 BlockBufferAllocator::normalizeSize(u32 size) {
    if (size <= 512)  return 512;
    if (size <= 1024) return 1024;
    if (size <= 2048) return 2048;
    if (size <= 4096) return 4096;
    return 0;
}

u8 BlockBufferAllocator::findFreeSlot(u32 usedMask, u8 slots) {
    for (u8 i = 0; i < slots; i++)
        if (!(usedMask & (1u << i))) return i;
    return 0xFF;
}

void BlockBufferAllocator::initialize() {
    for (int i = 0; i < MAX_BLOCK_SLAB; i++)
        slabs[i] = { nullptr, 0, 0, 0, 0 };
    pool = kernelMemory->createPool(MAX_BLOCK_SLAB);
}

u32 BlockBufferAllocator::allocate(u32 size) {
    u32 norm = normalizeSize(size);
    if (norm == 0) return 0;

    for (int s = 0; s < MAX_BLOCK_SLAB; s++) {
        if (slabs[s].page && slabs[s].blockSize == norm && slabs[s].freeCount > 0) {
            u8 si = findFreeSlot(slabs[s].usedMask, slabs[s].slots);
            slabs[s].usedMask  |= (1u << si);
            slabs[s].freeCount--;
            return (u32)((s + 1) << BUFFER_SLOT_BITS) | si;
        }
    }

    for (int s = 0; s < MAX_BLOCK_SLAB; s++) {
        if (!slabs[s].page) {
            u8 spp             = (u8)(4096 / norm);
            slabs[s].page      = pool->allocatePage();
            slabs[s].blockSize = norm;
            slabs[s].slots     = spp;
            slabs[s].freeCount = spp - 1;
            slabs[s].usedMask  = 1u;
            return (u32)((s + 1) << BUFFER_SLOT_BITS) | 0;
        }
    }

    return 0;
}

void BlockBufferAllocator::release(u32 bufferId) {
    if (bufferId == 0) return;
    u32 s  = (bufferId >> BUFFER_SLOT_BITS) - 1;
    u8  si = (u8)(bufferId & ((1u << BUFFER_SLOT_BITS) - 1));
    if (s >= MAX_BLOCK_SLAB) return;
    slabs[s].usedMask  &= ~(1u << si);
    slabs[s].freeCount++;
}

void* BlockBufferAllocator::get(u32 bufferId) {
    if (bufferId == 0) return nullptr;
    u32 s  = (bufferId >> BUFFER_SLOT_BITS) - 1;
    u8  si = (u8)(bufferId & ((1u << BUFFER_SLOT_BITS) - 1));
    if (s >= MAX_BLOCK_SLAB) return nullptr;
    return (u8*)slabs[s].page + (u32)si * slabs[s].blockSize;
}

LabStats BlockBufferAllocator::getStats() const {
    LabStats st = { 0, 0, 0, 0 };
    for (int i = 0; i < MAX_BLOCK_SLAB; i++) {
        if (!slabs[i].page) continue;
        u32 used = slabs[i].slots - slabs[i].freeCount;
        st.pagesReserved++;
        st.slotsTotal += slabs[i].slots;
        st.slotsUsed  += used;
        if (used > 0) st.pagesActive++;
    }
    return st;
}
