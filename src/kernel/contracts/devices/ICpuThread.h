#ifndef ICPUTHREAD_H
#define ICPUTHREAD_H
#include "../../defines/types.h"

class ICpuCore;

//Unidad logica de ejecucion — APIC ID en x86, hart id en RISC-V.
//Es la entidad que el scheduler asigna a cada hilo de proceso.
class ICpuThread
{
public:
    virtual u32         logicalId()                               = 0;
    virtual ICpuCore*   parentCore()                              = 0;
    virtual bool        online()                                  = 0;
    virtual bool        bootstrap()                               = 0;
    virtual void        setCurrent(void* thread)                  = 0;
    virtual void*       current()                                 = 0;
    virtual void        halt()                                    = 0;
    virtual void        sendInterrupt(u32 vector,
                                      ICpuThread* target)         = 0;
    virtual ~ICpuThread(){}
};

#endif
