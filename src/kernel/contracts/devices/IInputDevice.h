#ifndef IINPUTDEVICE_H
#define IINPUTDEVICE_H
#include "../../defines/types.h"

class IInputEventListener;

//Dispositivo capaz de producir input: teclado (scancodes), mouse
//(movimiento/botones), touchscreen, joystick. Es un OBSERVABLE — publica
//eventos hacia un listener via setEventListener(). read() consume desde la
//cola interna del driver (fallback).
//No extiende IDevice: los drivers concretos heredan ambos explícitamente.
class IInputDevice {
public:
    virtual ~IInputDevice() {}
    //Retorna bytes leidos (1 char en teclado, sizeof(MouseMap) en mouse, ...),
    //o 0 si size insuficiente. Bloquea si no hay datos.
    virtual int  read(void* buffer, u32 size)             = 0;
    //Registra el sink al que el device entrega los eventos publicados desde
    //su IRQ handler. Contrato genérico — el device no conoce al manager.
    virtual void setEventListener(IInputEventListener* l) = 0;
};

#endif
