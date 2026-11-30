#pragma once
#include "../../contracts/object/IProcessHandleObject.h"
#include "../../defines/types.h"

class ProcGlobalInfo : public IProcessHandleObject {
public:
    ~ProcGlobalInfo() override;
    int  read(void* buffer, u32 size) override;
    int  getSize() override;
    const char* typeName() const override { return "proc-global-info"; }
private:
    void generate();
    char* json_      = nullptr;
    u32   offset_    = 0;
    u32   length_    = 0;
    bool  generated_ = false;
};
