#include "X64CpuDevice.h"
#include "X64CpuInfo.h"
#include "../../contracts/devices/deviceids.h"
#include "../../libs/string/kconversion.h"

X64CpuDevice::X64CpuDevice() : owner(nullptr), coreCount_(0), topologyComplete_(false) {
    countBuf_[0] = '0'; countBuf_[1] = 0;
}

void* X64CpuDevice::queryInterface(u32 iid) {
    if (iid == IID_CPU)           return (ICpuDevice*)  this;
    if (iid == IID_DEVICE_EXPORT) return (IDeviceExport*) this;
    if (iid == IID_DEVICE_INFO)   return (IDeviceInfo*)  this;
    return nullptr;
}

ICpuCore* X64CpuDevice::getCore(u32 index) {
    return index < coreCount_ ? &cores_[index] : nullptr;
}

bool X64CpuDevice::hasFPU() { return owner && owner->getcpuFeaturesEDX().FPU; }
bool X64CpuDevice::hasSMP() { return owner && owner->smp.getcountProcessador() > 1; }

u32 X64CpuDevice::propertyCount() { return owner ? 7u : 0u; }

bool X64CpuDevice::property(u32 index, const char*& key, const char*& value) {
    if (!owner) return false;
    switch (index) {
        case 0: key = "Vendor";      value = (const char*) owner->getcpuVendor();                  return true;
        case 1: key = "FPU";         value = owner->getcpuFeaturesEDX().FPU  ? "yes" : "no";      return true;
        case 2: key = "SMT";         value = owner->getcpuFeaturesEDX().HTT  ? "yes" : "no";      return true;
        case 3: key = "SMP";         value = owner->smp.getcountProcessador() > 1 ? "yes" : "no"; return true;
        case 4: key = "SSE3";        value = owner->getcpuFeaturesECX().SSE3 ? "yes" : "no";      return true;
        case 5: key = "AVX";         value = owner->getcpuFeaturesECX().AVX  ? "yes" : "no";      return true;
        case 6: key = "LogicalCPUs"; value = countBuf_;                                            return true;
    }
    return false;
}

void X64CpuDevice::createBootstrapCore(Cpus* slot, u32 lapicId) {
    cores_[0].init(slot, 0, lapicId, true);
    coreCount_ = 1;
}

ICpuCore* X64CpuDevice::addCore(Cpus* slot, u32 lapicId) {
    if (coreCount_ >= 10) return nullptr;
    cores_[coreCount_].init(slot, coreCount_, lapicId, false);
    return &cores_[coreCount_++];
}

void X64CpuDevice::markTopologyComplete() {
    topologyComplete_ = true;
    KConversion conv;
    conv.IntToStrChar((int) coreCount_, countBuf_);
}
