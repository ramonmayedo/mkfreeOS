#ifndef GIMAGE_H
#define GIMAGE_H
#include "../core/gwidget.h"
#include "../../basics/gbitmap.h"

enum ImageScaleMode {
    ismNone,    // dibuja 1:1 desde esquina superior-izquierda
    ismCenter   // centra la imagen dentro del widget (sin escalar)
};

// Widget pasivo que muestra un GgraphicsBitmap.
// Soporta carga directa de PNG (.loadPng) e ICO (.loadIco).
// No focusable, no interactivo.
class GImage : public GWidget {
public:
    GImage(int x, int y, int w, int h);
    ~GImage();

    // Asigna bitmap externo (no owned — la app es responsable de borrarlo).
    void             setBitmap(GgraphicsBitmap* bm);
    GgraphicsBitmap* bitmap() const { return _bitmap; }

    // Cargadores de conveniencia — el bitmap resultante es owned por GImage.
    bool loadPng(const char* path);
    bool loadIco(const char* path, int w, int h);

    void           setScaleMode(ImageScaleMode m);
    ImageScaleMode scaleMode() const { return _scaleMode; }

    Gsize preferredSize() const override;
    void  onPaint(PaintContext& ctx) override;

private:
    GgraphicsBitmap* _bitmap;
    bool             _owned;      // true → GImage borra _bitmap al reemplazar o en dtor
    ImageScaleMode   _scaleMode;

    void replaceBitmap(GgraphicsBitmap* bm, bool owned);
};

#endif
