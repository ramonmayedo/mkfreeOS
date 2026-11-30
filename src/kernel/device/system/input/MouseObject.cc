#include "MouseObject.h"
#include "../../../contracts/managers/IInputManagerPublic.h"
#include "../../../contracts/devices/deviceids.h"
#include "../../../defines/errno.h"
#include "../../../drivers/ps2/mouse/PS2MouseDevice.h"   //MouseMap struct

MouseObject::MouseObject(IInputManagerPublic* m) : input(m) {}

int MouseObject::read(void* buf, u32 size) {
    if (size < sizeof(MouseMap)) return 0;
    InputEvent e;
    if (input->readEvent(INPUT_DEV_MOUSE, e) == -EAGAIN) return DEV_WAIT;
    MouseMap* m = (MouseMap*) buf;
    m->dx = 0; m->dy = 0; m->dz = 0; m->buttons = 0;
    if (e.type == INPUT_MOUSE_MOVE) {
        m->dx      = (short)(e.value >> 16);
        m->dy      = (short)(e.value & 0xffff);
        m->buttons = e.code;
    } else if (e.type == INPUT_MOUSE_WHEEL) {
        m->dz = (int)(signed char)(e.value & 0xFF);
    }
    return sizeof(MouseMap);
}

int MouseObject::waitObject() { return (int) INPUT_DEV_MOUSE; }
