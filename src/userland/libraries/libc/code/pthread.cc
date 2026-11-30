/*Copyright (C) 2019  Ramón Mayedo Morales (mkfreeos@gmail.com)

This program is free software: you can redistribute it and/or modify
it under the terms of the GNU General Public License as published by
the Free Software Foundation, either version 3 of the License, or
(at your option) any later version.

This program is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU General Public License for more details.

You should have received a copy of the GNU General Public License
along with this program.  If not, see <http://www.gnu.org/licenses/>
*/

//POSIX pthread. La convención de llamada del trampoline usa cdecl x86-32 estandar;
//el kernel coloca (start_routine, arg) en la pila del nuevo thread para que el
//prologo generado por el compilador los reciba como parametros formales.

#include "../includes/pthread.h"
#include "../includes/semaphore.h"
#include "../includes/syscall.h"
#include "../includes/sys/types.h"

//SYNC con src/kernel/core/syscall/abi/AdminProcessAbi.h — subcomandos de
//sysAdminProcess. Duplicados aqui porque userspace no incluye headers kernel.
enum commandAdminProcess {
    cmpCreateThread  = 3,
    cmpKillThread    = 4,
    cmpExitThread    = 14,
    cmpJoinThread    = 15,
    cmpDetachThread  = 16,
    cmpGetThreadId   = 17,
    cmpYieldThread   = 18,
    cmpCondWait      = 19,
    cmpCondSignal    = 20,
    cmpCondBroadcast = 21
};

//Trampoline en C puro. El kernel deja la pila con [ESP+4] = start_routine y
//[ESP+8] = arg (cdecl x86-32); el prologo de esta funcion los recoge como
//parametros formales. Cuando start_routine retorna, ejecutamos pthread_exit
//pasandole el retval en EAX -> aqui `rv`. pthread_exit es noreturn.
extern "C" void _pthread_trampoline(void *(*start_routine)(void *), void *arg) {
    void *rv = start_routine(arg);
    pthread_exit(rv);
}

//---- Thread lifecycle ---------------------------------------------------

int pthread_create(pthread_t *thread, const pthread_attr_t *attr,
                   void *(*start_routine)(void *), void *arg) {
    int tid = (int) sysCall_4(sysAdminProcess, cmpCreateThread,
                              (uintptr_t) _pthread_trampoline,
                              (uintptr_t) start_routine,
                              (uintptr_t) arg);
    if (tid < 0) return -1;
    if (thread) *thread = tid;
    //attr.detached = PTHREAD_CREATE_DETACHED → detach post-create. Race con
    //un join concurrente es teorico (nadie mas conoce el tid todavia).
    if (attr && attr->detached == PTHREAD_CREATE_DETACHED) pthread_detach(tid);
    return 0;
}

void pthread_exit(void *retval) {
    sysCall_2(sysAdminProcess, cmpExitThread, (uintptr_t) retval);
    //cmpExitThread es noreturn en el kernel — este loop es red de seguridad
    //defensiva si algo saliera mal en el dispatch.
    while (1) {}
}

int pthread_join(pthread_t thread, void **retval) {
    void *rv = 0;
    int r = (int) sysCall_3(sysAdminProcess, cmpJoinThread,
                            (uintptr_t) thread, (uintptr_t) &rv);
    if (r != 0) return -1;
    if (retval) *retval = rv;
    return 0;
}

int pthread_detach(pthread_t thread) {
    return (int) sysCall_2(sysAdminProcess, cmpDetachThread, (uintptr_t) thread);
}

int pthread_cancel(pthread_t thread) {
    //Ruta = kthread. cancelThread en el kernel marca exitValue=0 y notifica joiners.
    //No hay cancellation points / cleanup handlers — cancelacion asincrona simple.
    return (int) sysCall_2(sysAdminProcess, cmpKillThread, (uintptr_t) thread);
}

pthread_t pthread_self(void) {
    return (pthread_t) sysCall_1(sysAdminProcess, cmpGetThreadId);
}

int pthread_equal(pthread_t t1, pthread_t t2) {
    return t1 == t2;
}

//---- Attr ---------------------------------------------------------------

int pthread_attr_init(pthread_attr_t *attr) {
    if (!attr) return -1;
    attr->detached = PTHREAD_CREATE_JOINABLE;
    return 0;
}

int pthread_attr_destroy(pthread_attr_t *attr) {
    (void) attr;
    return 0;
}

int pthread_attr_setdetachstate(pthread_attr_t *attr, int state) {
    if (!attr) return -1;
    if (state != PTHREAD_CREATE_JOINABLE && state != PTHREAD_CREATE_DETACHED) return -1;
    attr->detached = state;
    return 0;
}

int pthread_attr_getdetachstate(const pthread_attr_t *attr, int *state) {
    if (!attr || !state) return -1;
    *state = attr->detached;
    return 0;
}

//---- Mutex --------------------------------------------------------------

int pthread_mutex_init(pthread_mutex_t *mutex, const pthread_mutexattr_t *attr) {
    (void) attr;
    if (!mutex) return -1;
    //Semaforo binario: value=1 → primer lock lo baja a 0, resto espera hasta unlock.
    return sem_init(&mutex->_sem, 0, 1);
}

int pthread_mutex_destroy(pthread_mutex_t *mutex) {
    if (!mutex || mutex->_sem < 0) return -1;
    return sem_destroy(&mutex->_sem);
}

int pthread_mutex_lock(pthread_mutex_t *mutex) {
    if (!mutex) return -1;
    //Lazy init para PTHREAD_MUTEX_INITIALIZER. Race conocido si dos threads
    //hacen el primer lock a la vez — no thread-safe, no crítico en la practica.
    if (mutex->_sem < 0) {
        if (pthread_mutex_init(mutex, 0) != 0) return -1;
    }
    return sem_wait(&mutex->_sem);
}

int pthread_mutex_trylock(pthread_mutex_t *mutex) {
    if (!mutex || mutex->_sem < 0) return -1;
    return sem_trywait(&mutex->_sem);
}

int pthread_mutex_unlock(pthread_mutex_t *mutex) {
    if (!mutex || mutex->_sem < 0) return -1;
    return sem_post(&mutex->_sem);
}

//---- Condition variables ------------------------------------------------

int pthread_cond_init(pthread_cond_t *cond, const pthread_condattr_t *attr) {
    (void) attr;
    if (!cond) return -1;
    cond->_init = 1;
    return 0;
}

int pthread_cond_destroy(pthread_cond_t *cond) {
    if (!cond) return -1;
    cond->_init = 0;
    return 0;
}

//pthread_cond_wait — atomicidad unlock+register+block+relock resuelta 100% en
//el kernel dentro de cmpCondWait (sección cli/sti). No re-lockeamos aquí:
//el syscall retorna con el mutex ya adquirido.
int pthread_cond_wait(pthread_cond_t *cond, pthread_mutex_t *mutex) {
    if (!cond || !mutex || mutex->_sem < 0) return -1;
    int r = (int) sysCall_3(sysAdminProcess, cmpCondWait,
                            (uintptr_t) cond, (uintptr_t) mutex->_sem);
    return (r != 0) ? -1 : 0;
}

int pthread_cond_signal(pthread_cond_t *cond) {
    if (!cond) return -1;
    return (int) sysCall_2(sysAdminProcess, cmpCondSignal, (uintptr_t) cond);
}

int pthread_cond_broadcast(pthread_cond_t *cond) {
    if (!cond) return -1;
    return (int) sysCall_2(sysAdminProcess, cmpCondBroadcast, (uintptr_t) cond);
}

//---- One-time init ------------------------------------------------------

//Mutex global — protege chequeo/set de _state. pthread_once se usa tipicamente
//durante init de librerias; la contencion es rara. Lazy init via
//PTHREAD_MUTEX_INITIALIZER dispara la primera vez que alguien lockea.
static pthread_mutex_t _pthread_once_lock = PTHREAD_MUTEX_INITIALIZER;

int pthread_once(pthread_once_t *once, void (*init)(void)) {
    if (!once || !init) return -1;
    //Fast path racy pero seguro: _state solo transita 0→1 monotonamente y las
    //lecturas de int en x86 son atomicas. Si ya está hecho, salir sin lock.
    if (once->_state) return 0;
    pthread_mutex_lock(&_pthread_once_lock);
    if (!once->_state) {
        init();
        once->_state = 1;
    }
    pthread_mutex_unlock(&_pthread_once_lock);
    return 0;
}
