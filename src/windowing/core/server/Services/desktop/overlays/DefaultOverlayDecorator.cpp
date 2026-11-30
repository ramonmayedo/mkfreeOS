#include "DefaultOverlayDecorator.h"
#include <basics/canvasPainter.h>

DefaultOverlayDecorator::DefaultOverlayDecorator() {
    _bgColor     = 0x00202020;
    _borderColor = 0x00404040;
    _margin      = 6;
}

void DefaultOverlayDecorator::paint(GcanvasPainter *painter, Grect outerRect,
                                    Grect &contentRectOut) {
    painter->drawRect(outerRect, _bgColor);
    painter->borderColor(1, outerRect, _borderColor);
    contentRectOut = Grect(outerRect.x() + _margin,
                           outerRect.y() + _margin,
                           outerRect.width()  - _margin * 2,
                           outerRect.height() - _margin * 2);
}
