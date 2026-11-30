#pragma once
#include "IInfoNode.h"
//#include "../../contracts/devices/IDeviceInfo.h"   // → core/device/info/
#include "../../../contracts/devices/IDeviceInfo.h"

class DeviceInfoRoot : public IInfoNode {
public:
    DeviceInfoRoot(IDeviceInfo* info) : info_(info) {}

    const char* name()          override { return "device"; }
    u32         propertyCount() override { return info_->propertyCount(); }

    bool getProperty(u32 i, const char*& k, const char*& v) override {
        return info_->property(i, k, v);
    }

    u32        childCount()  override { return 0; }
    IInfoNode* child(u32)    override { return nullptr; }

private:
    IDeviceInfo* info_;
};
