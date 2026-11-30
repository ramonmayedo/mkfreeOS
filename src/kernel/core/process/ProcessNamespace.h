#pragma once
#include "../../contracts/filesystem/IVirtualMount.h"
//#include "../../storage/filesystem/IVirtualMount.h"   // → contracts/filesystem/

class VirtualFileSystem;

class ProcessNamespace : public IVirtualMount {
public:
    void initialize(VirtualFileSystem* fs);
    const char* getName() override { return "proc"; }
    IProcessHandleObject* open(const char* path, int flags) override;
};
