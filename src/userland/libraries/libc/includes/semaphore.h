#ifndef SEMAPHORE_H
#define SEMAPHORE_H

//POSIX unnamed semaphores. sem_t es un fd opaco al kernel (int).
//El pshared flag se ignora por ahora (kernel decide por sysExclusion).
typedef int sem_t;

int sem_init    (sem_t *sem, int pshared, unsigned int value);
int sem_wait    (sem_t *sem);
int sem_trywait (sem_t *sem);
int sem_post    (sem_t *sem);
int sem_destroy (sem_t *sem);
int sem_getvalue(sem_t *sem, int *value);

#endif
