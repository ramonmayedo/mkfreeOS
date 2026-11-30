#ifndef SHAREDMEMORYABI_H
#define SHAREDMEMORYABI_H

//SYNC WITH: library/code/shm.cc — cualquier cambio aqui debe reflejarse alli.
//Subcomandos de sysSharedMemory.

enum commandSharedMemory {
    cmsGetZone     = 1,   //shmget(key, size, flags). Returns shmid o -1.
    cmsAddZone     = 2,   //(legacy — sin callers vivos)
    cmsSharedZone  = 3,   //shmat (id, &size_out). Returns virt addr o 0.
    cmsDetachZone  = 4,   //shmdt (addr). Returns 0/-1.
    cmsCtlZone     = 5    //shmctl(id, cmd, &buf). cmd = IPC_STAT | IPC_RMID.
};

#endif
