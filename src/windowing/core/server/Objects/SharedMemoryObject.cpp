#include "SharedMemoryObject.h"

SharedMemoryObject::SharedMemoryObject(int shmid) : _shmid(shmid) {}

int SharedMemoryObject::command(int /*opcode*/, const void* /*data*/, int /*size*/) {
    //Sin operaciones per-opcode por ahora. Si aparece uso (redimensionar,
    //re-attach, ...) se anaden aqui.
    return -1;
}

void SharedMemoryObject::destroy() {
    //IPC_RMID lo hace destroyWindow al destruir la ventana (dueno unico del segmento).
    delete this;
}
