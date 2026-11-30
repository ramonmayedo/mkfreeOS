#ifndef ICLIENTSHMSERVICE_H
#define ICLIENTSHMSERVICE_H

class IClientSharedMemory {
public:
    virtual ~IClientSharedMemory() {}
    virtual void* data()   = 0;
    virtual int   key()    = 0;
    virtual void  detach() = 0;
};

class IClientShmService {
public:
    virtual ~IClientShmService() {}
    virtual IClientSharedMemory* create(int bytes) = 0;  //shmget+shmat privado
    virtual IClientSharedMemory* attach(int key)   = 0;  //shmat a segmento existente
};

#endif
