#ifndef canvasPainter
#define canvasPainter
#include "grect.h"
#include "gcolor.h"
#include "isurface.h"
#include "font.h"
#include "cstring.h"

class GgraphicsBitmap;

class GcanvasPainter {
public:
    GcanvasPainter(ISurface *acanvas);
    void reset(ISurface* s);

    //API unificada de estado: un save/restore snapshottea offset Y clip
    //juntos, sin two separate stacks. Profundidad maxima: kMaxPaintDepth.
    void save();
    void restore();
    void translate(int dx, int dy);
    void intersectClip(const Grect& localRect);

    //API legada — se mantiene para compatibilidad. Internamente usa el
    //mismo stack que save/restore; deben llamarse en pares.
    void pushOffset(int dx, int dy);
    void popOffset();
    void pushClip(const Grect &localRect);
    void popClip();

    int drawRect(Grect rect, Gcolor color);
    int drawRectBorder(Grect rect, Gcolor colorRect, Gcolor colorBorder);
    int drawRectGradient(Grect rect, Gcolor color, Gcolor color1);
    int drawCircle(Grect rect, Gcolor color);
    int drawCircleBorder(Grect rect, Gcolor colorFill, Gcolor colorBorder);
    int borderColor(int width, Grect rect, Gcolor color);
    int drawText(Grect rect, int margin, Gfont *font, string text, Gcolor color, int textAlignment);
    int drawGlyp(Grect rect, int margin, Gfont *font, char car, Gcolor color);
    int drawBitmap(GgraphicsBitmap *bitmap, Grect rect, int x, int y);
    int drawBitmapTransparent(GgraphicsBitmap *bitmap, Grect rect, Gcolor color);
    int changeBackGroundColorBitmap(GgraphicsBitmap *bitmap, Gcolor oldColor, Gcolor newColor);
    int drawBitmapAlpha(GgraphicsBitmap *bitmap, Grect rect, int x, int y);
    int drawBitmap(GgraphicsBitmap *bitmap, Grect rect);
    int backgroundColor(Gcolor color);
    int copyBitmap(GgraphicsBitmap *bitmap);
    void iputc(int x, int y, Gcolor &color, Gfont &font, const char c);
    void iputc(int x, int y, Gcolor &fontColor, Gcolor &backGroundColor, Gfont &font, const char c);
    void setCanvasRect(const Grect &rect);
    ISurface *canvas;
    Grect  cutRect;
    Gpoint pointRect;
    ~GcanvasPainter();
private:
    struct PainterState {
        Gpoint offset;
        Grect  clip;
    };
    static const int kMaxPaintDepth = 32;
    PainterState _stateStack[kMaxPaintDepth];
    int          _stateDepth;
    void hspan(int y, int x0, int x1, int color);
    void fillCircleImpl(int cx, int cy, int r, int color);
};
#endif
