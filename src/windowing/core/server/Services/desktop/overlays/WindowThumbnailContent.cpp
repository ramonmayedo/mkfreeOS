#include "WindowThumbnailContent.h"
#include "../../windows/Window.h"
#include "../../WindowServer.h"
#include "../../../Composer/Composer.h"
#include "../../../Composer/DecorationRenderer.h"
#include <basics/canvasPainter.h>
#include <basics/font.h>

extern WindowServer *windowServer;

WindowThumbnailContent::WindowThumbnailContent(Window *target) {
    _target = target;
}

int WindowThumbnailContent::targetId() const {
    return _target ? _target->wid : 0;
}

void WindowThumbnailContent::paint(GcanvasPainter *painter, Grect contentRect) {
    if (!_target || !_target->painter || !_target->painter->canvas) return;

    //Layout dentro del contentRect: thumbnail arriba, título en strip inferior.
    Grect thumbRect(contentRect.x(), contentRect.y(),
                    contentRect.width(),
                    contentRect.height() - TITLE_STRIP_H - 2);
    Grect titleRect(contentRect.x(),
                    thumbRect.y() + thumbRect.height() + 2,
                    contentRect.width(), TITLE_STRIP_H);

    //Downscale del SHM del target. SHM row-stride = full window width; el área
    //válida de contenido cliente termina en (height - titleH) filas — el resto
    //no lo escribe el cliente.
    int titleH   = windowServer->composer->decoration()->titleHeight();
    int srcStride = _target->frameRect.width();
    int srcW      = _target->frameRect.width();
    int srcH      = _target->frameRect.height() - titleH;
    if (srcH < 1) srcH = 1;
    const int *srcData = (const int *) _target->painter->canvas->data();
    _downscale(painter, thumbRect, srcData, srcW, srcH, srcStride);

    //Título centrado en la strip inferior.
    Gfont *font = new Gfont();
    painter->drawText(titleRect, 4, font,
                      const_cast<string &>(_target->caption).c_str(),
                      0x00ffffff, talignCenter);
    delete font;
}

void WindowThumbnailContent::_downscale(GcanvasPainter *painter, Grect dst,
                                        const int *src, int srcW, int srcH, int srcStride) {
    if (!painter || !painter->canvas) return;
    if (srcW <= 0 || srcH <= 0) return;
    int *dstBuf   = (int *) painter->canvas->data();
    int dstStride = painter->canvas->stride();
    int dstW = dst.width();
    int dstH = dst.height();
    if (dstW <= 0 || dstH <= 0) return;
    int dstX = dst.x();
    int dstY = dst.y();
    //Nearest-neighbor — barato para thumbnails <300px.
    for (int y = 0; y < dstH; y++) {
        int sy = (y * srcH) / dstH;
        const int *srcRow = src + sy * srcStride;
        int *dstRow = dstBuf + (dstY + y) * dstStride + dstX;
        for (int x = 0; x < dstW; x++) {
            int sx = (x * srcW) / dstW;
            dstRow[x] = srcRow[sx];
        }
    }
}
