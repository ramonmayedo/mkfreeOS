#ifndef IWAITMANAGER_H
#define IWAITMANAGER_H
#include "../../defines/types.h"

class Thread;

//Razones limpias, sin las colisiones de defines/enums.h
//(cmdCommandSleep=1, cmdScreeSleep=1, cmdMouseLock=1 son el mismo valor hoy).
enum WaitReason {
    WAIT_IPC_MESSAGE   = 1,   //object = pid del proceso destino
    WAIT_INPUT         = 2,   //object = INPUT_DEV_KEYBOARD, INPUT_DEV_MOUSE, ...
    WAIT_MUTEX         = 3,   //object = puntero al Mutex (informativo)
    WAIT_SEMAPHORE     = 4,   //object = puntero (u32) a la instancia Semaphore
    WAIT_JOIN          = 5,   //object = tid del thread al que estamos esperando
    WAIT_COND          = 6,   //object = direccion userspace del pthread_cond_t
    WAIT_SOCKET_RECV   = 7,   //object = puntero (u32) al Socket receptor
    WAIT_SOCKET_ACCEPT = 8,   //object = puntero (u32) al Socket listener
    WAIT_PROCESS_EXIT  = 9,   //object = pid del hijo que estamos esperando (waitpid)
    //Sender bloqueado escribiendo hacia un socket cuyo ring esta lleno.
    //Se despierta cuando el receptor drena bytes (recv) o cuando el destino
    //cierra su lectura (shutdown/destroy). Simetria con WAIT_SOCKET_RECV.
    WAIT_SOCKET_SEND   = 10,  //object = puntero (u32) al Socket destino (peer del sender)
};

//Registro puro de threads esperando por (reason, object). No sabe de scheduler
//ni de bloqueo — solo administra la lista. La orquestacion (block + schedule
//tras registerWait; wakeThread tras wakeOne) vive en AdminProcess.
class IWaitManager {
public:
    virtual ~IWaitManager() {}
    virtual void initialize() = 0;
    //Idempotente: si t ya esta registrado (con cualquier reason/object) es no-op.
    virtual void registerWait(Thread* t, WaitReason reason, u32 object) = 0;
    //Saca el primer waiter matching de la cola. NO despierta el thread —
    //eso lo hace el Scheduler afuera. Devuelve true si habia match y escribe
    //el thread en *outThread; false si no habia nadie.
    virtual bool dequeueWaiter(WaitReason reason, u32 object, Thread** outThread) = 0;
    virtual bool isWaiting(Thread* t) = 0;
    //El thread cambio de condicion — deja de esperar por decision propia
    //(ejemplo futuro: select cancela sockets restantes cuando uno responde).
    virtual void cancelWait(Thread* t) = 0;
    //El thread muere (exit/kill/destroy) — cleanup de cualquier registro.
    virtual void removeThread(Thread* t) = 0;
};

#endif
