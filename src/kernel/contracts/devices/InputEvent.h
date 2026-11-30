#ifndef INPUTEVENT_H
#define INPUTEVENT_H
#include "../../defines/types.h"
#include "KeyCode.h"

//Evento discreto emitido por cualquier IInputDevice (teclado, mouse, touch,
//gamepad, joystick, tablet). Layout de 16 bytes — mismo tamano en toda arch.
//
//Semantica de `code`/`value` por tipo:
//  KEY_PRESS/KEY_RELEASE  -> code = KeyCode fisico (enum),
//                            value = KeyModifier bitfield (snapshot).
//  MOUSE_MOVE             -> code = 0,   value = (dx<<16)|dy o similar.
//  MOUSE_BUTTON           -> code = boton, value = pressed?
//  MOUSE_WHEEL            -> code = 0,   value = delta con signo.
struct InputEvent {
    u32 type;      //INPUT_KEY_PRESS, INPUT_KEY_RELEASE, INPUT_MOUSE_MOVE, ...
    u32 device;    //id del dispositivo emisor (INPUT_DEV_KEYBOARD, ...)
    u32 code;      //KeyCode (teclado), boton (mouse), axis id (gamepad), ...
    u32 value;     //KeyModifier bitfield (teclado), dx/presion/eje (otros).
};

//IDs de dispositivo — convencion inicial, extender segun se agreguen.
enum {
    INPUT_DEV_KEYBOARD = 1,
    INPUT_DEV_MOUSE    = 2,
};

//Tipos de evento — convencion inicial.
enum {
    INPUT_KEY_PRESS    = 1,
    INPUT_KEY_RELEASE  = 2,
    INPUT_MOUSE_MOVE   = 3,
    INPUT_MOUSE_BUTTON = 4,
    INPUT_MOUSE_WHEEL  = 5,
};

#endif
