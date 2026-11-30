#pragma once
#include "../../contracts/object/IProcessHandleObject.h"
#include "../../defines/types.h"

class SysMemCacheInfo : public IProcessHandleObject {
public:
    ~SysMemCacheInfo() override;
    int  read(void* buffer, u32 size) override;
    int  getSize() override;
    const char* typeName() const override { return "sys-mem-cache"; }
private:
    void generate();
    char* json_      = nullptr;
    u32   offset_    = 0;
    u32   length_    = 0;
    bool  generated_ = false;
};
