#include "SocketRingBuffer.h"
#include "../memory/KernelPagePool.h"
#include "../memory/VmConstants.h"
#include "../sync/LockGuard.h"

SocketRingBuffer::SocketRingBuffer(KernelPagePool* apool)
    : pool(apool), capacity(VM_PAGE_SIZE), head(0), tail(0) {
    buffer = pool->allocatePage();
    //KernelPagePool no expone allocateZeroPage — el uso "ring" no requiere
    //cero-inicializacion (head/tail marcan validez).
}

SocketRingBuffer::~SocketRingBuffer() {
    if (buffer) pool->freePage(buffer);
}

//Fix SMP (Fase 4e): todo el critical section bajo _lock. Serializa MP
//writers al mismo inbox (dos sockets con el mismo peer). count = head-tail
//con wrap unsigned.
u32 SocketRingBuffer::write(const void* src, u32 bytes) {
    if (buffer == 0 || bytes == 0) return 0;
    LockGuard<SpinlockIrq> g(&_lock);
    u32 canWrite = capacity - (head - tail);
    if (bytes > canWrite) bytes = canWrite;
    const u8* s = (const u8*) src;
    for (u32 i = 0; i < bytes; i++) {
        buffer[(head + i) % capacity] = s[i];
    }
    head += bytes;
    return bytes;
}

//Fix SMP (Fase 4e): todo el critical section bajo _lock. Serializa MC
//readers concurrentes sobre el mismo inbox.
u32 SocketRingBuffer::read(void* dst, u32 bytes) {
    if (buffer == 0 || bytes == 0) return 0;
    LockGuard<SpinlockIrq> g(&_lock);
    u32 canRead = head - tail;
    if (bytes > canRead) bytes = canRead;
    u8* d = (u8*) dst;
    for (u32 i = 0; i < bytes; i++) {
        d[i] = buffer[(tail + i) % capacity];
    }
    tail += bytes;
    return bytes;
}

u32 SocketRingBuffer::available() const {
    LockGuard<SpinlockIrq> g(&_lock);
    return head - tail;
}

u32  SocketRingBuffer::free()  const {
    LockGuard<SpinlockIrq> g(&_lock);
    return capacity - (head - tail);
}

bool SocketRingBuffer::empty() const {
    LockGuard<SpinlockIrq> g(&_lock);
    return head == tail;
}
