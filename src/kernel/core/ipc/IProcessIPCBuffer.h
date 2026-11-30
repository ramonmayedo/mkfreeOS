#ifndef IPROCESSIPCBUFFER_H
#define IPROCESSIPCBUFFER_H
#include "../../defines/types.h"

//Buffer IPC propio del proceso — abstraccion del storage.
//read/write hacen bounds check + memcpy internamente.
//data()/size() exponen la region cruda para consumidores kernel-side
//(por ej. drivers que hacen DMA in-place, futuro debugger).
class IProcessIPCBuffer {
public:
    virtual ~IProcessIPCBuffer() {}
    virtual void* data() = 0;
    virtual u32   size() const = 0;
    virtual bool  read(u32 offset, void* dst, u32 bytes) = 0;
    virtual bool  write(u32 offset, const void* src, u32 bytes) = 0;
};

#endif
