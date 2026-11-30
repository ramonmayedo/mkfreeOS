#ifndef GICON_H
#define GICON_H
#include "gbitmap.h"
#include "list.h"
#include <stdio.h>

struct GIconFrame {
    int              width;
    int              height;
    int              bpp;
    GgraphicsBitmap* bitmap;   // owned por GIcon
};

// Carga un archivo .ico y expone cada resolución como GgraphicsBitmap*.
// Soporta frames BMP (32bpp y 24bpp) y frames PNG incrustados.
class GIcon {
public:
    GIcon();
    ~GIcon();

    bool             load(const char* path);
    GgraphicsBitmap* getBitmap(int width, int height) const;

private:
    Clist<GIconFrame*> _frames;

    bool parseBmpFrame(FILE* f, long offset, int dataSize, GIconFrame* out);
    bool parsePngFrame(FILE* f, long offset, int dataSize, GIconFrame* out);
};

#endif
