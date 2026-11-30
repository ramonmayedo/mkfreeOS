#ifndef SHAREDMEMORYOBJECT_H
#define SHAREDMEMORYOBJECT_H
#include "IServerObject.h"

//Handle a un segmento SHM del kernel (obtenido con shmget). Refcounted:
//si N ventanas comparten el mismo buffer, cada una hace retain() al
//asignarlo y release() al morir. Cuando la ultima ref cae, destroy()
//ejecuta shmctl(IPC_RMID) — libera el segmento en el kernel.
//
//Fixea el leak documentado en windowservice.cpp:170 — hoy cada Window
//destruida deja un segmento huerfano hasta que muere el server.
//
//Uso actual: composicion interna de WindowObject (1 SHM por Window).
//Si en el futuro aparece SHM compartida entre ventanas/procesos, se
//puede exponer como handle publico en la HandleTable.
class SharedMemoryObject : public IServerObject {
public:
    explicit SharedMemoryObject(int shmid);
    int  command(int opcode, const void* data, int size) override;
    const char* typeName() const override { return "shm"; }
    int shmid() const { return _shmid; }

protected:
    void destroy() override;

private:
    int _shmid;
};

#endif
