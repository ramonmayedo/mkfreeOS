#include "gimage.h"
#include "imagerenderer.h"
#include "../../basics/png.h"
#include "../../basics/gicon.h"
#include <memory.h>

GImage::GImage(int x, int y, int w, int h)
    : GWidget(x, y, w, h),
      _bitmap(0),
      _owned(false),
      _scaleMode(ismNone) {}

GImage::~GImage() {
    if (_owned) delete _bitmap;
}

void GImage::setBitmap(GgraphicsBitmap* bm) {
    replaceBitmap(bm, false);
}

bool GImage::loadPng(const char* path) {
    Gpng loader;
    GgraphicsBitmap* bm = loader.loadPNG(path);
    if (!bm) return false;
    replaceBitmap(bm, true);
    return true;
}

bool GImage::loadIco(const char* path, int w, int h) {
    GIcon icon;
    if (!icon.load(path)) return false;
    GgraphicsBitmap* src = icon.getBitmap(w, h);
    if (!src) return false;
    // GIcon owna sus bitmaps y se destruye al salir de scope → copiar
    GgraphicsBitmap* copy = new GgraphicsBitmap(src->width(), src->height());
    memcpy(copy->getGraphicsBitmap(), src->getGraphicsBitmap(),
           src->width() * src->height() * (int)sizeof(int));
    replaceBitmap(copy, true);
    return true;
}

void GImage::setScaleMode(ImageScaleMode m) {
    _scaleMode = m;
    invalidate();
}

Gsize GImage::preferredSize() const {
    if (_bitmap)
        return Gsize(_bitmap->width(), _bitmap->height());
    return _bounds.size();
}

void GImage::onPaint(PaintContext& ctx) {
    ctx.widgetState = wstNone;
    ImageRenderer::paint(ctx, *this);
}

void GImage::replaceBitmap(GgraphicsBitmap* bm, bool owned) {
    if (_owned) delete _bitmap;
    _bitmap = bm;
    _owned  = owned;
    invalidate();
}
