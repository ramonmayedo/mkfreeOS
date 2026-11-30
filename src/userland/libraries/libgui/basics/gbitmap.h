#ifndef gbitmapH
#define gbitmapH

#include "grect.h"
#include "gcolor.h"
#include "font.h"
#include "isurface.h"

//Buffer de pixeles off-screen. Owna sus pixeles (nunca externo).
//Implementa ISurface para que GcanvasPainter pueda pintarlo directamente.
class GgraphicsBitmap : public ISurface {
public:
    GgraphicsBitmap(int width, int height);
    GgraphicsBitmap(Gfont *font, Gcolor bkColor, Gcolor fnColor, const char car);
    ~GgraphicsBitmap();

    //ISurface — inline: se llaman en el hot path del compositor por cada pixel.
    inline void*       data()             override { return _pixels; }
    inline int         width()  const     override { return _width; }
    inline int         height() const     override { return _height; }
    inline int         stride() const     override { return _width; }
    PixelFormat format() const            override { return PF_ARGB8888; }
    void        invalidate(Grect&)        override {}
    void        present()                 override {}
    inline int* getLine(int y)            override { return _pixels + y * _width; }

    //Acceso directo al buffer completo (usado por copyBitmap, changeBackground).
    int* getGraphicsBitmap() { return _pixels; }

    void resizeBitmap(int newWidth, int newHeight) override;
private:
    int* _pixels;
    int  _width;
    int  _height;
};
#endif
