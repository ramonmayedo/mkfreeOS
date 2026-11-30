#include "KernelPageIpcBuffer.h"
#include "../../core/memory/MemoryPool.h"
#include "../memory/VmConstants.h"
#include "../score.h"

extern KernelCore core;

KernelPageIpcBuffer::KernelPageIpcBuffer(MemoryPool* apool) : pool(apool) {
    page = pool->allocateZeroPage();
}

KernelPageIpcBuffer::~KernelPageIpcBuffer() {
    pool->freePage(page);
}

void* KernelPageIpcBuffer::data() {
    return page;
}

u32 KernelPageIpcBuffer::size() const {
    return VM_PAGE_SIZE;
}

bool KernelPageIpcBuffer::read(u32 offset, void* dst, u32 bytes) {
    if (offset + bytes > VM_PAGE_SIZE) return false;
    core.memory.memcpy((char*) dst, (char*) page + offset, bytes);
    return true;
}

bool KernelPageIpcBuffer::write(u32 offset, const void* src, u32 bytes) {
    if (offset + bytes > VM_PAGE_SIZE) return false;
    core.memory.memcpy((char*) page + offset, (char*) src, bytes);
    return true;
}
