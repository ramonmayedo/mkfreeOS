#include "gbitmap.h"
#include "canvasPainter.h"
#include "templates.h"

GgraphicsBitmap::GgraphicsBitmap(int width, int height)
    : _width(width), _height(height) {
    _pixels = new int[width * height];
    fastFill32((u32*)_pixels, 0, (u32)(width * height));
}

GgraphicsBitmap::GgraphicsBitmap(Gfont *font, Gcolor bkColor, Gcolor fnColor, const char car)
    : _width(font->width), _height(font->height) {
    _pixels = new int[font->width * font->height];
    GcanvasPainter painter(this);
    painter.backgroundColor(bkColor);
    painter.drawGlyp(Grect(0, 0, 0, 0), 0, font, car, fnColor);
}

void GgraphicsBitmap::resizeBitmap(int newWidth, int newHeight) {
    int* newBuffer = new int[newWidth * newHeight];
    fastFill32((u32*)newBuffer, 0, (u32)(newWidth * newHeight));
    delete[] _pixels;
    _pixels  = newBuffer;
    _width   = newWidth;
    _height  = newHeight;
}

GgraphicsBitmap::~GgraphicsBitmap() {
    delete[] _pixels;
}
