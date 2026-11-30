#ifndef ISYNCHRONIZATION_H
#define ISYNCHRONIZATION_H

#include "IMutex.h"
#include "ISemaphore.h"

//Fabrica de primitivas de sincronizacion. La impl concreta (POSIX, spinlock,
//mock para tests) se inyecta en el composition root (main). El nucleo del
//server depende SOLO de esta interfaz — igual que ISharedMemoryService
//abstrae SHM y IWindowTransport abstrae el transporte.
class ISynchronization {
public:
    virtual ~ISynchronization() {}
    //Devuelven objetos owned por el caller.
    virtual IMutex*     createMutex()                                = 0;
    virtual ISemaphore* createSemaphore(int initial)                 = 0;
    //Lanza un thread desacoplado. El caller no necesita pthread_t.
    virtual void        spawnDetached(void* (*fn)(void*), void* arg) = 0;
};

#endif
