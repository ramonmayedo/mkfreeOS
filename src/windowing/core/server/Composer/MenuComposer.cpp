#include "MenuComposer.h"
#include "BitmapBlitter.h"

MenuComposer::MenuComposer()  {}
MenuComposer::~MenuComposer() {}

void MenuComposer::composeMenu(const RenderWindow& rw, int* dest, int destStride,
                               const Grect& damageRect) {
    Grect draw = rw.drawRect;
    draw &= damageRect;
    if (draw.isEmpty()) return;
    int* d = dest + draw.left() + draw.top() * destStride;
    int* s = (int*)rw.contentPixels
             + (draw.y() - rw.drawRect.y()) * rw.contentStride
             + (draw.x() - rw.drawRect.x());
    BitmapBlitter::copy(s, d, draw.height(), draw.width(), rw.contentStride, destStride);
}
