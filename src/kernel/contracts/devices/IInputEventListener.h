#ifndef IINPUTEVENTLISTENER_H
#define IINPUTEVENTLISTENER_H
#include "InputEvent.h"

//Sink genérico de eventos de input. Cualquier IInputDevice puede publicar
//eventos hacia un listener via IInputDevice::setEventListener(). El manager
//del input (InputManager) implementa este contrato para recibir eventos
//desde los devices que registra por subscription.
class IInputEventListener {
public:
    virtual ~IInputEventListener() {}
    virtual void onInputEvent(const InputEvent& e) = 0;
};

#endif
