#pragma once
//#include "../../contracts/object/IProcessHandleObject.h"   // → core/device/info/
#include "../../../contracts/object/IProcessHandleObject.h"
#include "DeviceInfoRoot.h"

class IDeviceInfo;

class DeviceInfoObject : public IProcessHandleObject {
public:
    DeviceInfoObject(IDeviceInfo* info);
    ~DeviceInfoObject() override;

    int read(void* buffer, u32 size) override;
    int getSize() override;
    const char* typeName() const override { return "device-info"; }

private:
    void generate();

    DeviceInfoRoot* root_;
    char             json_[4096];
    u32              offset_;
    u32              length_;
    bool             generated_;
};
