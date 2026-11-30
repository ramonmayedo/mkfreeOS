#ifndef IINPUTMANAGERPUBLIC_H
#define IINPUTMANAGERPUBLIC_H
#include "../../defines/types.h"
#include "../devices/InputEvent.h"

//API "hacia fuera" del InputManager — lo que un handle wrapper (KeyboardObject,
//MouseObject) puede invocar para consumir eventos filtrados por device id.
//Los devices ya no consumen el manager: publican via IInputEventListener
//(sink genérico) que el InputManager implementa.
class IInputManagerPublic {
public:
    virtual ~IInputManagerPublic() {}
    virtual int readEvent(u32 deviceId, InputEvent& e) = 0;
};

#endif
