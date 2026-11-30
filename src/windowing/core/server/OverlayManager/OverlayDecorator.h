#ifndef OVERLAYDECORATOR_H
#define OVERLAYDECORATOR_H
#include <basics/grect.h>

class GcanvasPainter;

//Estrategia para pintar el chrome de un Overlay (background, borde, futura
//sombra). Se ejecuta ANTES del OverlayContent en el orden de refresh. Devuelve
//por out-param el rect interior donde el content puede pintar libremente.
class OverlayDecorator {
public:
    virtual ~OverlayDecorator() {}
    virtual void paint(GcanvasPainter *painter, Grect outerRect,
                       Grect &contentRectOut) = 0;
};

#endif
