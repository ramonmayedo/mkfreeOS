#ifndef ICPUDEVICE_H
#define ICPUDEVICE_H
#include "IDevice.h"
#include "ICpuCore.h"

//Procesador fisico (socket/package). queryInterface(IID_CPU) retorna este contrato.
//Solo comportamiento que el kernel necesita — datos descriptivos en IDeviceInfo.
class ICpuDevice : public IDevice
{
public:
    virtual u32       coreCount()          = 0;
    virtual ICpuCore* getCore(u32 index)   = 0;
    virtual bool      hasSMP()             = 0;
    virtual bool      hasFPU()             = 0;
    virtual bool      isTopologyComplete() = 0;
    virtual ~ICpuDevice(){}
};

#endif
