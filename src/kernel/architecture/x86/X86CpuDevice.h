#pragma once
#include "../../contracts/devices/ICpuDevice.h"
#include "../../contracts/devices/IDeviceInfo.h"
#include "../../contracts/devices/IDeviceExport.h"
#include "X86Core.h"

class X86CpuInfo;

class X86CpuDevice : public ICpuDevice, public IDeviceExport, public IDeviceInfo {
public:
    X86CpuDevice();

    void* queryInterface(u32 iid) override;

    //IDeviceExport
    const char* getClassName() override { return "cpu"; }
    const char* getName()      override { return "x86"; }

    //ICpuDevice
    u32       coreCount()          override { return coreCount_; }
    ICpuCore* getCore(u32 index)   override;
    bool      hasFPU()             override;
    bool      hasSMP()             override;
    bool      isTopologyComplete() override { return topologyComplete_; }

    //IDeviceInfo
    u32  propertyCount() override;
    bool property(u32 index, const char*& key, const char*& value) override;

    void      createBootstrapCore(Cpus* slot, u32 lapicId);
    ICpuCore* addCore(Cpus* slot, u32 lapicId);
    void      markTopologyComplete();

    X86CpuInfo* owner;   //retro-puntero para leer vendor/features — asignado en initialized()

private:
    X86Core cores_[10];
    u32      coreCount_;
    bool     topologyComplete_;
    char     countBuf_[12];   //coreCount_ formateado como cadena
};
