#ifndef OVERLAYCONTENT_H
#define OVERLAYCONTENT_H
#include <basics/grect.h>

class GcanvasPainter;

//Estrategia para pintar el contenido interior de un Overlay. El decorator
//pinta el chrome (bg + borde) y devuelve el sub-rect en el que este content
//puede dibujar libremente. El painter ya está bindeado a la surface local del
//Overlay — el content NO debe crear ni owner ningún painter.
class OverlayContent {
public:
    virtual ~OverlayContent() {}
    virtual void paint(GcanvasPainter *painter, Grect contentRect) = 0;
};

#endif
