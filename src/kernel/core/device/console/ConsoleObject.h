#pragma once
#include "../../../contracts/object/IProcessHandleObject.h"
#include "../../../defines/types.h"

class IConsole;

//Handle POSIX per-proceso sobre una IConsole. Fabricado por
//Console::createHandle() (IProcessHandleProvider) cuando el VFS resuelve
//un path "a/console" via DeviceManager::createHandle(device).
//
//close() destruye solo el handle — la console global sobrevive.
class ConsoleObject : public IProcessHandleObject {
public:
    ConsoleObject(IConsole* c);
    int  read (void*, u32)          override;
    int  write(void* buf, u32 size) override;
    int  ioctl(u32 cmd, void* arg)  override;
    const char* typeName() const    override { return "console"; }
private:
    IConsole* console;
};
