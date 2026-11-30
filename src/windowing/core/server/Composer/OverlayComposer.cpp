#include "OverlayComposer.h"
#include "BitmapBlitter.h"

OverlayComposer::OverlayComposer()  {}
OverlayComposer::~OverlayComposer() {}

void OverlayComposer::composeOverlay(const RenderWindow &rw, int *dest,
                                     int destStride, const Grect &damageRect) {
    Grect draw = rw.drawRect;
    draw &= damageRect;
    if (draw.isEmpty()) return;
    int *d = dest + draw.left() + draw.top() * destStride;
    int *s = (int *) rw.contentPixels
             + (draw.y() - rw.drawRect.y()) * rw.contentStride
             + (draw.x() - rw.drawRect.x());
    if (rw.renderMode == wrAlpha) {
        BitmapBlitter::blend(s, d, draw.height(), draw.width(),
                             rw.contentStride, destStride, rw.opacity);
    } else {
        BitmapBlitter::copy(s, d, draw.height(), draw.width(),
                            rw.contentStride, destStride);
    }
}
