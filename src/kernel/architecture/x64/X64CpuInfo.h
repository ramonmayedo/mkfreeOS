#ifndef X64CPUINFO_H
#define X64CPUINFO_H
#include "../../defines/types.h"
#include "includes/CpuTypes.h"
#include "Smp.h"
#include "X64CpuDevice.h"

class X64CpuInfo {
public:
    X64CpuInfo();
    void initialized();
    u8* getcpuVendor();
    void readMSR(u32 &low, u32 &high, u32 msr);
    void writeMSR(u32 low, u32 high, u32 msr);
    FeaturesEDX getcpuFeaturesEDX();
    FeaturesECX getcpuFeaturesECX();
    Cpus * operator[](int index);
    Cpus * getCpu(int lapicId);
    void initializedCpus();
    Smp         smp;
    u32          countCpus;
    X64CpuDevice cpuDevice;
private:
    u8* cpuVendor[13];
    FeaturesEDX cpuFeaturesEDX;
    FeaturesECX cpuFeaturesECX;
    Cpus cpus[10];
protected:
    void getCPUId();
};

#endif
