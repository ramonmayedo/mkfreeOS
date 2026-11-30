#ifndef PTHREAD_H
#define PTHREAD_H

//POSIX threads. Slice 1 (base): create/join/exit/detach/self/equal + sched_yield.
//Slice 2 (esta ronda): cancel + mutex + attr(detachstate). Falta para full compat:
//pthread_cond_*, TLS (pthread_key_*), stack size configurable.

#include "semaphore.h"   //sem_t — pthread_mutex_t se implementa sobre semaforo binario

typedef int pthread_t;

//---- Atributos ----------------------------------------------------------
//Actualmente sólo se soporta detachstate. Stack size y prioridad quedan fuera
//del scope de esta ronda.
typedef struct {
    int detached;   //PTHREAD_CREATE_JOINABLE (0) | PTHREAD_CREATE_DETACHED (1)
} pthread_attr_t;

#define PTHREAD_CREATE_JOINABLE  0
#define PTHREAD_CREATE_DETACHED  1

//---- Mutex --------------------------------------------------------------
//Wrapper sobre sem_t con value=1. PTHREAD_MUTEX_INITIALIZER pone _sem=-1
//(sentinel "no inicializado") — el primer lock hace lazy init. No es
//thread-safe: para init compartido entre threads, usar pthread_mutex_init
//explicito desde un solo thread antes de cederselo a otros.
typedef struct {
    sem_t _sem;
} pthread_mutex_t;

typedef struct { int _reserved; } pthread_mutexattr_t;

#define PTHREAD_MUTEX_INITIALIZER  { -1 }

//---- Condition variables ------------------------------------------------
//Sin estado interno propio — la identidad la da la direccion de la variable
//(el kernel usa &cond como token para WAIT_COND). _init es un marcador
//informativo (1 = viva, 0 = destruida) para atrapar use-after-destroy.
typedef struct { int _init; } pthread_cond_t;
typedef struct { int _reserved; } pthread_condattr_t;

#define PTHREAD_COND_INITIALIZER  { 1 }

//---- One-time init ------------------------------------------------------
//_state: 0 = pending, 1 = done.
typedef struct { int _state; } pthread_once_t;

#define PTHREAD_ONCE_INIT  { 0 }

#ifdef __cplusplus
extern "C" {
#endif

//---- Thread lifecycle ---------------------------------------------------
int       pthread_create (pthread_t *thread,
                          const pthread_attr_t *attr,
                          void *(*start_routine)(void *),
                          void *arg);
int       pthread_join   (pthread_t thread, void **retval);
int       pthread_detach (pthread_t thread);
int       pthread_cancel (pthread_t thread);
__attribute__((noreturn)) void pthread_exit(void *retval);
pthread_t pthread_self   (void);
int       pthread_equal  (pthread_t t1, pthread_t t2);

//---- Attr ---------------------------------------------------------------
int       pthread_attr_init          (pthread_attr_t *attr);
int       pthread_attr_destroy       (pthread_attr_t *attr);
int       pthread_attr_setdetachstate(pthread_attr_t *attr, int state);
int       pthread_attr_getdetachstate(const pthread_attr_t *attr, int *state);

//---- Mutex --------------------------------------------------------------
int       pthread_mutex_init   (pthread_mutex_t *mutex, const pthread_mutexattr_t *attr);
int       pthread_mutex_destroy(pthread_mutex_t *mutex);
int       pthread_mutex_lock   (pthread_mutex_t *mutex);
int       pthread_mutex_trylock(pthread_mutex_t *mutex);
int       pthread_mutex_unlock (pthread_mutex_t *mutex);

//---- Condition variables ------------------------------------------------
int       pthread_cond_init     (pthread_cond_t *cond, const pthread_condattr_t *attr);
int       pthread_cond_destroy  (pthread_cond_t *cond);
int       pthread_cond_wait     (pthread_cond_t *cond, pthread_mutex_t *mutex);
int       pthread_cond_signal   (pthread_cond_t *cond);
int       pthread_cond_broadcast(pthread_cond_t *cond);

//---- One-time init ------------------------------------------------------
int       pthread_once(pthread_once_t *once_control, void (*init_routine)(void));

#ifdef __cplusplus
}
#endif

#endif
