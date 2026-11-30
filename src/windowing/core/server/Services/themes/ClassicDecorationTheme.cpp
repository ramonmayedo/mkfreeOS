#include "ClassicDecorationTheme.h"
#include <basics/gbitmap.h>
#include <basics/canvasPainter.h>
#include <basics/grect.h>
#include <basics/font.h>
#include <basics/png.h>
#include <string.h>

ClassicDecorationTheme::ClassicDecorationTheme()
    : _titleFont(0), _iconFont(0),
      _btnClose(0), _btnMax(0), _btnMin(0), _btnRestore(0) {
    _titleFont = new Gfont();
    _iconFont  = new Gfont("a/system/fonts/Marlett.fnt");
    int bg      = buttonBackground();
    int closeFg = 0x00df0d02;
    int minFg   = 0x0001742f;
    int maxFg   = 0x00000080;
    //Los bitmaps de botón se crean a drawSize (20×20). La fuente Marlett es
    //más pequeña (font.width × font.height); el glifo se centra dentro del
    //bitmap para que drawBitmap no lea fuera del stride de la fuente.
    _btnClose   = createButtonBitmap('r', closeFg);
    _btnMax     = createButtonBitmap('1', maxFg);
    _btnMin     = createButtonBitmap('0', minFg);
    _btnRestore = createButtonBitmap('2', maxFg);
}

GgraphicsBitmap* ClassicDecorationTheme::createButtonBitmap(char glyph, int fg) {
    int dw = buttons().drawSize.width();
    int dh = buttons().drawSize.height();
    int ox = (dw - _iconFont->width)  / 2;
    int oy = (dh - _iconFont->height) / 2;
    GgraphicsBitmap* bmp = new GgraphicsBitmap(dw, dh);
    GcanvasPainter p(bmp);
    p.drawRect(Grect(0, 0, dw, dh), Gcolor(buttonBackground()));
    p.drawGlyp(Grect(ox, oy, 0, 0), 0, _iconFont, glyph, Gcolor(fg));
    return bmp;
}

ClassicDecorationTheme::~ClassicDecorationTheme() {
    delete _titleFont;
    delete _iconFont;
    delete _btnClose;
    delete _btnMax;
    delete _btnMin;
    delete _btnRestore;
    while (_iconCache.count()) {
        IconEntry* e = _iconCache.removeFirst();
        if (e->path)   delete[] e->path;
        if (e->bitmap) delete e->bitmap;
        delete e;
    }
}

GgraphicsBitmap* ClassicDecorationTheme::getIcon(const char* path) {
    if (!path || !*path) return 0;
    for (int i = 0; i < _iconCache.count(); i++) {
        IconEntry* e = _iconCache.getItem(i);
        if (strcmp(e->path, path) == 0) return e->bitmap;
    }
    GgraphicsBitmap* bmp = Gpng().loadPNG((char*) path);
    if (!bmp) return 0;
    int len = strlen(path);
    char* copy = new char[len + 1];
    for (int i = 0; i <= len; i++) copy[i] = path[i];
    IconEntry* e = new IconEntry;
    e->path   = copy;
    e->bitmap = bmp;
    _iconCache.add(e);
    return bmp;
}
