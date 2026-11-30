#pragma once
#include "../../contracts/object/IProcessHandleObject.h"
#include "../../defines/types.h"

class SysMemDeviceInfo : public IProcessHandleObject {
public:
    ~SysMemDeviceInfo() override;
    int  read(void* buffer, u32 size) override;
    int  getSize() override;
    const char* typeName() const override { return "sys-mem-device"; }
private:
    void generate();
    char* json_      = nullptr;
    u32   offset_    = 0;
    u32   length_    = 0;
    bool  generated_ = false;
};
