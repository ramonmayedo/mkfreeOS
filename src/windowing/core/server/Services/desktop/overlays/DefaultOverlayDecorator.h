#ifndef DEFAULTOVERLAYDECORATOR_H
#define DEFAULTOVERLAYDECORATOR_H
#include "../../../OverlayManager/OverlayDecorator.h"

//Decorator estándar: fondo oscuro sólido + borde de 1 px. Devuelve el rect
//interior deflado por un margen. Sin sombra (iter 3+). Sin rounded corners
//(iter 3+, requiere shape).
class DefaultOverlayDecorator : public OverlayDecorator {
public:
    DefaultOverlayDecorator();
    void paint(GcanvasPainter *painter, Grect outerRect,
               Grect &contentRectOut) override;
private:
    int _bgColor;
    int _borderColor;
    int _margin;
};

#endif
