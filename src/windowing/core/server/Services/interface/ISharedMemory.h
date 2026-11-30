#ifndef ISHAREDMEMORY_H
#define ISHAREDMEMORY_H

//Abstraccion de un segmento de memoria compartida desde el punto de vista
//de UN proceso (el servidor). El proceso que llama a create() en
//ISharedMemoryService recibe un ISharedMemory* que representa su propio
//attachment (su shmat). Otro proceso (cliente) hace su propio shmat con
//el key() que se le comunica por protocolo.
class ISharedMemory {
public:
    virtual ~ISharedMemory() {}
    //Puntero al buffer mapeado en este proceso.
    virtual void* address() const = 0;
    virtual int   size()    const = 0;
    //Identificador opaco enviado al cliente para que haga su propio shmat.
    //En System V es el shmid devuelto por shmget.
    virtual int   key()     const = 0;
    //Libera el mapping de ESTE proceso (shmdt). Llamado por Frame::~Frame.
    //No destruye el segmento — eso lo hace ISharedMemoryService::destroy.
    virtual void  detach()        = 0;
};

#endif
