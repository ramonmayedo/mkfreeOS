#include "imagerenderer.h"
#include "gimage.h"
#include "../../basics/canvasPainter.h"
#include "../../basics/gbitmap.h"

void ImageRenderer::paint(PaintContext& ctx, const GImage& img) {
    if (!ctx.canvas) return;
    GgraphicsBitmap* bm = img.bitmap();
    if (!bm) return;

    if (img.scaleMode() == ismCenter) {
        int dx = (ctx.widgetRect.width()  - bm->width())  / 2;
        int dy = (ctx.widgetRect.height() - bm->height()) / 2;
        Grect dst(dx, dy, bm->width(), bm->height());
        ctx.canvas->drawBitmapAlpha(bm, dst, 0, 0);
    } else {
        ctx.canvas->drawBitmapAlpha(bm, ctx.widgetRect, 0, 0);
    }
}
