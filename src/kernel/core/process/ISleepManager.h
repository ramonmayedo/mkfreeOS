#ifndef ISLEEPMANAGER_H
#define ISLEEPMANAGER_H
#include "../../defines/types.h"

class Thread;

//Registro puro de threads durmiendo hasta un tick objetivo.
//No sabe de scheduler ni de bloqueo — solo administra la lista.
//La orquestacion (block + schedule tras addSleeper; wakeThread tras
//dequeueExpired) vive en AdminProcess.
class ISleepManager {
public:
    virtual ~ISleepManager() {}
    virtual void initialize() = 0;
    //Idempotente: si t ya esta durmiendo es no-op.
    virtual void addSleeper(Thread* t, u32 wakeupTick) = 0;
    //Saca el primer sleeper cuyo wakeupTick <= now. NO despierta el thread —
    //eso lo hace el Scheduler afuera. Devuelve true si habia expirado, escribe
    //el thread en *outThread; false si ninguno matcha.
    virtual bool dequeueExpired(u32 now, Thread** outThread) = 0;
    virtual bool isSleeping(Thread* t) = 0;
    //El thread interrumpe el sleep antes del timeout (senal, cancelacion).
    virtual void cancelSleep(Thread* t) = 0;
    //El thread muere (exit/kill/destroy) — cleanup de cualquier registro.
    virtual void removeThread(Thread* t) = 0;
};

#endif
