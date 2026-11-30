#pragma once
#include "../../contracts/filesystem/IVirtualMount.h"

class VirtualFileSystem;

class SysNamespace : public IVirtualMount {
public:
    void initialize(VirtualFileSystem* fs);
    const char* getName() override { return "sys"; }
    IProcessHandleObject* open(const char* path, int flags) override;
};
