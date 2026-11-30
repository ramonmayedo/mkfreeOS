#pragma once
#include "../../../contracts/object/IProcessHandleObject.h"
#include "../../../defines/types.h"
#include "../../../contracts/managers/IInputManagerPublic.h"
#include "../../../contracts/devices/deviceids.h"

//Handle POSIX per-process para el mouse del sistema. Fabricado por
//SystemMouseDevice::createHandle() cuando el VFS abre dev/input/mouse.
class MouseObject : public IProcessHandleObject {
public:
    MouseObject(IInputManagerPublic* manager);
    int  read(void* buf, u32 size) override;
    int  waitObject() override;
    const char* typeName() const override { return "mouse"; }
private:
    IInputManagerPublic* input;
};
