#pragma once
#include "../../../contracts/object/IProcessHandleObject.h"
#include "../../../defines/types.h"
#include "../../../contracts/managers/IInputManagerPublic.h"

//Handle POSIX per-process para el teclado del sistema. Fabricado por
//SystemKeyboardDevice::createHandle() cuando el VFS abre dev/input/keyboard.
class KeyboardObject : public IProcessHandleObject {
public:
    KeyboardObject(IInputManagerPublic* manager);
    int  read(void* buf, u32 size) override;
    int  waitObject() override;
    const char* typeName() const override { return "keyboard"; }
private:
    IInputManagerPublic* input;
};
