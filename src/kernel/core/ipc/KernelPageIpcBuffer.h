#ifndef KERNELPAGEIPCBUFFER_H
#define KERNELPAGEIPCBUFFER_H
#include "IProcessIPCBuffer.h"

class MemoryPool;

//Storage: 1 pagina zero-init del kernel pool. Simple y suficiente para
//el mailbox actual. Ownership: la pagina se libera en el dtor.
class KernelPageIpcBuffer : public IProcessIPCBuffer {
public:
    KernelPageIpcBuffer(MemoryPool* pool);
    ~KernelPageIpcBuffer() override;

    void* data() override;
    u32   size() const override;
    bool  read(u32 offset, void* dst, u32 bytes) override;
    bool  write(u32 offset, const void* src, u32 bytes) override;

private:
    MemoryPool* pool;
    u8*          page;
};

#endif
