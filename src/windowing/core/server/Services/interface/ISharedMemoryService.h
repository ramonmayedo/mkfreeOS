#ifndef ISHAREDMEMORYSERVICE_H
#define ISHAREDMEMORYSERVICE_H

class ISharedMemory;

//Fabrica + lifecycle de segmentos de memoria compartida.
//La implementacion concreta (System V, POSIX, etc.) se inyecta en el
//composition root (main). El nucleo del server depende SOLO de esta interfaz.
class ISharedMemoryService {
public:
    virtual ~ISharedMemoryService() {}
    //Crea un segmento nuevo y hace shmat del servidor. Devuelve ISharedMemory*
    //owned por el caller (Frame lo owna y lo destruye en su dtor).
    //Retorna 0 si falla (shmget o shmat fallaron).
    virtual ISharedMemory* create(int sizeBytes) = 0;
    //Adjunta a un segmento existente creado por otro proceso (cliente).
    //Retorna 0 si falla (shmat error). El caller hace delete del resultado.
    virtual ISharedMemory* attach(int key) = 0;
    //Marca el segmento identificado por key para borrado (IPC_RMID o equiv).
    //El kernel lo destruye cuando todos los procesos hayan hecho detach.
    //Llamado por WindowService::destroyWindow — unico dueno del lifetime.
    virtual void destroy(int key) = 0;
};

#endif
