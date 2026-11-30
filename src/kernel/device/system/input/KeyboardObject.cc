#include "KeyboardObject.h"
#include "../../../contracts/managers/IInputManagerPublic.h"
#include "../../../contracts/devices/deviceids.h"
#include "../../../defines/errno.h"

KeyboardObject::KeyboardObject(IInputManagerPublic* m) : input(m) {}

int KeyboardObject::read(void* buf, u32 size) {
    //Nuevo formato: expone InputEvent raw (16 bytes) por lectura. El driver
    //emite {KeyCode fisico, KeyModifier bitfield}; el consumidor decide como
    //traducir (via layout .klm). No hacemos char aqui — la responsabilidad
    //bajo esta ruta paso a userspace.
    if (size < sizeof(InputEvent)) return 0;
    InputEvent e;
    int r = input->readEvent(INPUT_DEV_KEYBOARD, e);
    if (r == -EAGAIN) return DEV_WAIT;
    if (r < 0)        return 0;
    for (u32 i = 0; i < sizeof(InputEvent); i++)
        ((char*) buf)[i] = ((char*) &e)[i];
    return (int) sizeof(InputEvent);
}

int KeyboardObject::waitObject() { return (int) INPUT_DEV_KEYBOARD; }
