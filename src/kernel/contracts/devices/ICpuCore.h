#ifndef ICPUCORE_H
#define ICPUCORE_H
#include "../../defines/types.h"
#include "ICpuThread.h"

enum CpuCoreType {
    CPU_CORE_UNKNOWN,
    CPU_CORE_PERFORMANCE,
    CPU_CORE_EFFICIENCY
};

//Nucleo fisico dentro de un socket. Puede tener 1..N threads logicos (SMT/HT).
class ICpuCore
{
public:
    virtual u32         id()                     = 0;
    virtual CpuCoreType type()                   = 0;
    virtual u64         frequencyHz()            = 0;
    virtual u32         threadCount()            = 0;
    virtual ICpuThread* getThread(u32 index)     = 0;
    virtual bool        online()                 = 0;
    virtual u32         l1CacheSize()            = 0;
    virtual u32         l2CacheSize()            = 0;
    virtual u32         l3CacheSize()            = 0;
    virtual ~ICpuCore(){}
};

#endif
