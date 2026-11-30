#ifndef SOCKET_RING_BUFFER_H
#define SOCKET_RING_BUFFER_H
#include "ISocketBuffer.h"
#include "../sync/Spinlock.h"

class KernelPagePool;

//Ring byte-buffer MPMC para el inbox de un Socket conectado.
//1 pagina kernel (4 KB) del pool acotado del subsistema socket.
//
//Threading (Fase 4e): SpinlockIrq protege head/tail/buffer. Antes era SPSC
//lock-free con atomic head/tail, pero bajo SMP dos escenarios rompian esa
//asuncion:
//  - MP en write: dos sockets s1,s2 con el mismo peer -> ambos writes al
//    mismo inbox -> race en head/buffer.
//  - MC en read: dos threads del owner haciendo recv() concurrentes -> race
//    en tail/buffer.
//La serializacion via SpinlockIrq es sencilla y correcta. Cost: ~15ns en
//path uncontended; ~4us worst-case copy bajo lock para write/read completos.
//
//count = head - tail (unsigned wrap). available() = count. free() = capacity-count.
class SocketRingBuffer : public ISocketBuffer {
public:
    SocketRingBuffer(KernelPagePool* pool);
    ~SocketRingBuffer() override;

    u32  write(const void* src, u32 bytes) override;   //bytes efectivamente escritos (>=0)
    u32  read (      void* dst, u32 bytes) override;   //bytes efectivamente leidos (>=0)
    u32  available() const override;                   //bytes readable
    u32  free() const override;                        //bytes writable
    bool empty() const override;

private:
    KernelPagePool* pool;
    u8*             buffer;      //4 KB de kernel page
    u32             capacity;    //= 4096
    //Fase 4e: protegidos por _lock. count = head - tail (unsigned wrap).
    u32             head;        //write pos
    u32             tail;        //read pos
    //Fix SMP (Fase 4e): mutable para permitir tomar en methods const
    //(available/free/empty). El lock muta savedState interno.
    mutable SpinlockIrq _lock;
};

#endif
