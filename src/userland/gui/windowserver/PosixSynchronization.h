#ifndef POSIXSYNCHRONIZATION_H
#define POSIXSYNCHRONIZATION_H

#include <Services/interface/ISynchronization.h>
#include <pthread.h>
#include <semaphore.h>

//TEMPORAL: trace de spawnDetached (pthread_create) para diagnosticar si el
//server acceptThread se queda bloqueado en pthread_create tras aceptar 1
//conexion.
#define MKF_TRACE_SPAWN 1
#ifdef MKF_TRACE_SPAWN
#include <conio.h>
#endif

//PosixMutex — wrapper RAII sobre pthread_mutex_t.
class PosixMutex : public IMutex {
public:
    PosixMutex()  { pthread_mutex_init(&_m, 0); }
    ~PosixMutex() { pthread_mutex_destroy(&_m); }
    void lock()   override { pthread_mutex_lock(&_m);   }
    void unlock() override { pthread_mutex_unlock(&_m); }
private:
    pthread_mutex_t _m;
};

//PosixSemaphore — wrapper RAII sobre sem_t.
class PosixSemaphore : public ISemaphore {
public:
    explicit PosixSemaphore(int initial) { sem_init(&_s, 0, initial); }
    ~PosixSemaphore()                   { sem_destroy(&_s); }
    void wait() override { sem_wait(&_s); }
    void post() override { sem_post(&_s); }
private:
    sem_t _s;
};

//Fabrica POSIX. Cada llamada crea un objeto owned por el caller.
class PosixSynchronization : public ISynchronization {
public:
    IMutex*     createMutex()                override { return new PosixMutex(); }
    ISemaphore* createSemaphore(int initial) override { return new PosixSemaphore(initial); }
    void spawnDetached(void* (*fn)(void*), void* arg) override {
#ifdef MKF_TRACE_SPAWN
        klog("[SPAWN] pre pthread_create", 0);
#endif
        pthread_t tid;
        int rc = pthread_create(&tid, 0, fn, arg);
#ifdef MKF_TRACE_SPAWN
        klog("[SPAWN] pthread_create rc", rc);
#endif
        pthread_detach(tid);
#ifdef MKF_TRACE_SPAWN
        klog("[SPAWN] post detach", 0);
#endif
    }
};

#endif
