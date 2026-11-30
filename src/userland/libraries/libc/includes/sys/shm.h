#ifndef SYS_SHM_H
#define SYS_SHM_H

#include <stddef.h>
#include <sys/types.h>

//POSIX System V shared memory. key=0 (IPC_PRIVATE) crea nueva zona anonima;
//key>0 attach a zona existente. flags soporta IPC_CREAT para crear si no
//existe. shmctl(id, IPC_STAT|IPC_RMID, buf) para inspeccion/destruccion.
typedef int key_t;

#define IPC_PRIVATE ((key_t) 0)
#define IPC_CREAT   01000     //shmget: crea si no existe
#define IPC_STAT    2         //shmctl: rellena shmid_ds
#define IPC_RMID    0         //shmctl: marca la zona para destruccion (System V)

struct shmid_ds {
    size_t shm_segsz;         //tamano de la zona en bytes
};

int   shmget(key_t key, size_t size, int shmflg);
void *shmat (int shmid, const void *shmaddr, int shmflg);
int   shmdt (const void *shmaddr);
int   shmctl(int shmid, int cmd, struct shmid_ds *buf);

#endif
