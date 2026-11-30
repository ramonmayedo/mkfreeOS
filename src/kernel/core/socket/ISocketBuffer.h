#ifndef ISOCKET_BUFFER_H
#define ISOCKET_BUFFER_H
#include "../../defines/types.h"

//Buffer byte-oriented para el inbox de un Socket. Contrato minimo: escribir
//bytes al final, leer bytes desde el inicio, y consultar disponibilidad.
//NO impone semantica de bloqueo — el bloqueo lo hace SocketManager (via
//SyncService::wait). Implementacion actual: SocketRingBuffer (4 KB kernel
//page). Futuras: growable, con backpressure, con locking real, etc.
class ISocketBuffer {
public:
    virtual ~ISocketBuffer() {}
    virtual u32  write(const void* src, u32 bytes) = 0;   //bytes efectivamente escritos
    virtual u32  read (      void* dst, u32 bytes) = 0;   //bytes efectivamente leidos
    virtual u32  available() const = 0;                   //bytes readable
    virtual u32  free() const = 0;                        //bytes writable
    virtual bool empty() const = 0;
};

#endif
