#ifndef IWINDOWEVENTLISTENER_H
#define IWINDOWEVENTLISTENER_H
#include "../windows/WindowEvent.h"

//Suscriptor de WindowEvent. Un solo entry point; el listener discrimina por
//ev.type. Default de no-override no aplica (metodo puro) — un listener existe
//porque le interesan eventos; forzar que declare qué hacer con ellos.
class IWindowEventListener {
public:
    virtual ~IWindowEventListener() {}
    virtual void onWindowEvent(WindowEvent& ev) = 0;
};

#endif
