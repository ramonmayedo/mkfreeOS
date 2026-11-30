#include "DesktopComposer.h"
#include "BitmapBlitter.h"

DesktopComposer::DesktopComposer()  {}
DesktopComposer::~DesktopComposer() {}

void DesktopComposer::composeDesktop(const RenderWindow& rw, int* dest, int destStride,
                                     const Grect& damageRect) {
    Grect draw = rw.drawRect;
    draw &= damageRect;
    if (draw.isEmpty()) return;
    int* dst = dest + draw.left() + draw.top() * destStride;
    int* src = (int*)rw.contentPixels
               + (draw.y() - rw.drawRect.y()) * rw.contentStride
               + (draw.x() - rw.drawRect.x());
    BitmapBlitter::copy(src, dst, draw.height(), draw.width(), rw.contentStride, destStride);
}
