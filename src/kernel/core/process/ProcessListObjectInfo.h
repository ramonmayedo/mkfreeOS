#pragma once
#include "../../contracts/object/IProcessHandleObject.h"
#include "ProcessManager.h"

class ProcessListObjectInfo : public IProcessHandleObject {
public:
    ProcessListObjectInfo(ProcessManager* table);
    ~ProcessListObjectInfo() override;
    int read(void* buffer, u32 size) override;
    int getSize() override;
private:
    void generate();
    static u32 calculateCpu(Process* p);
    ProcessManager* table_;
    char* json_;
    u32   offset_;
    u32   length_;
    bool  generated_;
};
