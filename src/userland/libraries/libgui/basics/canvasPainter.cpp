#include "canvasPainter.h"
#include "templates.h"
#include "png.h"

GcanvasPainter::GcanvasPainter(ISurface *acanvas) {
    canvas      = acanvas;
    cutRect     = Grect(0, 0, canvas->width(), canvas->height());
    pointRect   = Gpoint(0, 0);
    _stateDepth = 0;
}

void GcanvasPainter::reset(ISurface* s) {
    canvas      = s;
    cutRect     = Grect(0, 0, s->width(), s->height());
    pointRect   = Gpoint(0, 0);
    _stateDepth = 0;
}

void GcanvasPainter::save() {
    if (_stateDepth >= kMaxPaintDepth) return;
    _stateStack[_stateDepth].offset = pointRect;
    _stateStack[_stateDepth].clip   = cutRect;
    _stateDepth++;
}

void GcanvasPainter::restore() {
    if (_stateDepth <= 0) return;
    _stateDepth--;
    pointRect = _stateStack[_stateDepth].offset;
    cutRect   = _stateStack[_stateDepth].clip;
}

void GcanvasPainter::translate(int dx, int dy) {
    pointRect.move(dx, dy);
}

void GcanvasPainter::intersectClip(const Grect& localRect) {
    //localRect en coords logicas del caller (post-offset). Lo trasladamos
    //al espacio del bitmap antes de intersectar.
    Grect abs = localRect;
    abs.move(pointRect);
    cutRect &= abs;
}

void GcanvasPainter::pushOffset(int dx, int dy) { save(); translate(dx, dy); }
void GcanvasPainter::popOffset()                { restore(); }
void GcanvasPainter::pushClip(const Grect& r)   { save(); intersectClip(r); }
void GcanvasPainter::popClip()                  { restore(); }

int GcanvasPainter::drawRect(Grect rect, Gcolor color) {
    rect.move(pointRect);
    rect &= cutRect;
    if (rect.isEmpty()) return 0;
    int *linearBuffer = canvas->getLine(rect.top()) + rect.left();
    //Fuerza alpha=0xFF: el compositor del deco lee per-pixel alpha (ver
    //Gcomposer::blendCopyAlpha). Los literales del tema estilo 0x00rrggbb
    //darían pixels transparentes y el rect no se vería.
    int newColor = color.valColor() | 0xFF000000;
    int canvasWidth = canvas->width();
    int rectWidth = rect.width();
    int rectHeight = rect.height();
    for (int i = 0; i < rectHeight; i++) {
        fastFill32((u32*) linearBuffer, (u32) newColor, (u32) rectWidth);
        linearBuffer += canvasWidth;
    }
    return 0;
}

int GcanvasPainter::drawRectBorder(Grect rect, Gcolor colorRect, Gcolor colorBorder) {
    //origAbs: posicion natural del widget en coords absolutas del canvas.
    //newRect: area realmente escribible (origAbs recortado al clip activo).
    //Los flags edgeL/R/T/B detectan que lados de origAbs caen dentro de newRect
    //— solo en esos lados se escribe colorBorder. Asi el border se coloca en la
    //posicion real del widget, no en la arista del clip.
    Grect origAbs = rect;
    origAbs.move(pointRect);
    Grect newRect = origAbs;
    newRect &= cutRect;
    if (newRect.isEmpty()) return 0;
    bool edgeL = (newRect.x()                    == origAbs.x());
    bool edgeR = (newRect.x() + newRect.width()  == origAbs.x() + origAbs.width());
    bool edgeT = (newRect.y()                    == origAbs.y());
    bool edgeB = (newRect.y() + newRect.height() == origAbs.y() + origAbs.height());
    int *linearBuffer = canvas->getLine(newRect.top()) + newRect.left();
    int backColor  = colorRect.valColor()   | 0xFF000000;
    int colorBor   = colorBorder.valColor() | 0xFF000000;
    int canvasWidth = canvas->width();
    int w = newRect.width();
    int h = newRect.height();
    for (int i = 0; i < h; i++) {
        bool isBorderRow = ((i == 0) && edgeT) || ((i == h - 1) && edgeB);
        if (isBorderRow) {
            fastFill32((u32*)linearBuffer, (u32)colorBor, (u32)w);
        } else {
            fastFill32((u32*)linearBuffer, (u32)backColor, (u32)w);
            if (edgeL && w > 0) linearBuffer[0]     = colorBor;
            if (edgeR && w > 0) linearBuffer[w - 1] = colorBor;
        }
        linearBuffer += canvasWidth;
    }
    return 0;
}

int GcanvasPainter::drawRectGradient(Grect rect, Gcolor color, Gcolor color1) {
    Grect origRect = rect;
    origRect.move(pointRect);
    Grect clipped = origRect;
    clipped &= cutRect;
    if (clipped.isEmpty()) return 0;
    //Caso frecuente: ambos colores iguales → rect sólido, sin calcular gradiente.
    if (color == color1) {
        drawRect(rect, color);
        return 0;
    }
    //Fix A: puntero desde clipped, no desde el rect original.
    int *linearBuffer = canvas->getLine(clipped.top()) + clipped.left();
    //Punto fijo 16.16. h-1 es seguro aquí: color != color1 descarta h==1.
    int h     = origRect.height();
    int steps = h > 1 ? h - 1 : 1;   //guarda de division por cero
    int r = color.red()   << 16;
    int g = color.green() << 16;
    int b = color.blue()  << 16;
    int rStep = ((color1.red()   - color.red())   << 16) / steps;
    int gStep = ((color1.green() - color.green()) << 16) / steps;
    int bStep = ((color1.blue()  - color.blue())  << 16) / steps;
    int offset = clipped.top() - origRect.top();
    r += rStep * offset;
    g += gStep * offset;
    b += bStep * offset;
    int canvasWidth  = canvas->width();
    int clippedWidth = clipped.width();
    for (int y = 0; y < clipped.height(); y++) {
        //& 0xff en cada canal: evita corrupcion si el acumulador desborda el byte.
        u32 pixel = 0xFF000000
                  | (((r >> 16) & 0xff) << 16)
                  | (((g >> 16) & 0xff) << 8)
                  |  ((b >> 16) & 0xff);
        fastFill32((u32*) linearBuffer, pixel, (u32) clippedWidth);
        linearBuffer += canvasWidth;
        r += rStep; g += gStep; b += bStep;
    }
    return 0;
}

void GcanvasPainter::hspan(int y, int x0, int x1, int color) {
    if (y < cutRect.top() || y > cutRect.bottom()) return;
    int xa = x0 < cutRect.left()  ? cutRect.left()  : x0;
    int xb = x1 > cutRect.right() ? cutRect.right() : x1;
    if (xa > xb) return;
    fastFill32((u32*)(canvas->getLine(y) + xa), (u32)color, (u32)(xb - xa + 1));
}

void GcanvasPainter::fillCircleImpl(int cx, int cy, int r, int color) {
    //Algoritmo Midpoint Circle (Bresenham) con span filling.
    //O(r) iteraciones enteras sin multiplicaciones; los spans se llenan
    //con fastFill32 en O(ancho) cada uno.
    //
    //Invariante de simetria:
    //  hspan(cy-oy): mitad superior, span ancho (ox)
    //  hspan(cy+oy): mitad inferior, span ancho (solo si oy>0 para no repetir ecuador)
    //  hspan(cy-ox): zona polar superior, span estrecho (oy)
    //  hspan(cy+ox): zona polar inferior, span estrecho
    //  if (ox==oy) las zonas polares coinciden con las anchas — se omiten.
    int ox = r, oy = 0, err = 1 - r;
    while (ox >= oy) {
        hspan(cy - oy, cx - ox, cx + ox, color);
        if (oy) hspan(cy + oy, cx - ox, cx + ox, color);
        if (ox != oy) {
            hspan(cy - ox, cx - oy, cx + oy, color);
            hspan(cy + ox, cx - oy, cx + oy, color);
        }
        oy++;
        if (err < 0)
            err += 2 * oy + 1;
        else {
            ox--;
            err += 2 * (oy - ox + 1);
        }
    }
}

int GcanvasPainter::drawCircle(Grect rect, Gcolor color) {
    rect.move(pointRect);
    int side = rect.width() < rect.height() ? rect.width() : rect.height();
    int r    = (side - 1) / 2;
    if (r <= 0) return 0;
    int cx = rect.x() + rect.width()  / 2;
    int cy = rect.y() + rect.height() / 2;
    fillCircleImpl(cx, cy, r, color.valColor() | 0xFF000000);
    return 0;
}

int GcanvasPainter::drawCircleBorder(Grect rect, Gcolor colorFill, Gcolor colorBorder) {
    //Dos pasadas Midpoint, cada una O(r): exterior (borde) luego interior (r-1, relleno).
    //Produce anillo de 1px uniforme sin condicionales por pixel.
    rect.move(pointRect);
    int side = rect.width() < rect.height() ? rect.width() : rect.height();
    int r    = (side - 1) / 2;
    if (r <= 0) return 0;
    int cx = rect.x() + rect.width()  / 2;
    int cy = rect.y() + rect.height() / 2;
    fillCircleImpl(cx, cy, r,     colorBorder.valColor() | 0xFF000000);
    if (r > 1)
        fillCircleImpl(cx, cy, r - 1, colorFill.valColor()   | 0xFF000000);
    return 0;
}

int GcanvasPainter::borderColor(int bw, Grect rect, Gcolor color) {
    //rect aporta solo width/height; la posicion la da pointRect del painter.
    //Barras horizontales (top/bottom) cubren el ancho completo incluyendo esquinas.
    //Barras verticales (left/right) son interiores [bw .. h-bw] para que cada
    //pixel de borde se pinte exactamente una vez.
    int w = rect.width();
    int h = rect.height();
    drawRect(Grect(0,      0,      w,  bw), color);          //top
    drawRect(Grect(0,      h - bw, w,  bw), color);          //bottom
    drawRect(Grect(0,      bw,     bw, h - 2 * bw), color);  //left  (interior)
    drawRect(Grect(w - bw, bw,     bw, h - 2 * bw), color);  //right (interior)
    return 0;
}

int GcanvasPainter::drawBitmap(GgraphicsBitmap *bitmap, Grect rect, int x, int y) {
    Grect orig = rect;
    orig.move(pointRect);
    Grect clipped = orig;
    clipped &= cutRect;
    if (clipped.isEmpty()) return 0;
    //Fix B: cuando el rect se clipa por izq/arriba, avanzar el puntero
    //fuente en el bitmap por los mismos pixels — antes copiaba desde
    //(x,y) fijo y desalineaba.
    int srcXAdj = clipped.left() - orig.left();
    int srcYAdj = clipped.top()  - orig.top();
    int *buffer    = bitmap->getLine(y + srcYAdj) + (x + srcXAdj);
    int *bufferDes = canvas->getLine(clipped.top()) + clipped.left();
    int canvasWidth  = canvas->width();
    int bitmapWidth  = bitmap->width();
    int clippedWidth = clipped.width();
    int clippedHeight = clipped.height();
    for (int i = 0; i < clippedHeight; i++) {
        fastCopy((u32*) bufferDes, (u32*) buffer, (u32) clippedWidth);
        buffer    += bitmapWidth;
        bufferDes += canvasWidth;
    }
    return 1;
}

int GcanvasPainter::drawBitmapTransparent(GgraphicsBitmap *bitmap, Grect rect, Gcolor color) {
    //Fix C: clipping simétrico a drawBitmap. Antes no clipaba nada y
    //writes fuera del canvas si el rect se salía.
    Grect orig = rect;
    orig.move(pointRect);
    Grect clipped = orig;
    clipped &= cutRect;
    if (clipped.isEmpty()) return 0;
    int srcXAdj = clipped.left() - orig.left();
    int srcYAdj = clipped.top()  - orig.top();
    int *linearBuffer      = canvas->getLine(clipped.top()) + clipped.left();
    int *linerBufferOrigen = bitmap->getLine(srcYAdj) + srcXAdj;
    int valColor = color.valColor();
    int canvasWidth  = canvas->width();
    int bitmapWidth  = bitmap->width();
    int clippedWidth  = clipped.width();
    int clippedHeight = clipped.height();
    for (int i = 0; i < clippedHeight; i++) {
        for (int j = 0; j < clippedWidth; j++)
            if (linerBufferOrigen[j] != valColor)
                linearBuffer[j] = linerBufferOrigen[j];
        linearBuffer      += canvasWidth;
        linerBufferOrigen += bitmapWidth;
    }
    return 0;
}

int GcanvasPainter::changeBackGroundColorBitmap(GgraphicsBitmap* bitmap, Gcolor oldColor, Gcolor newColor) {
    int *linearBuffer = bitmap->getGraphicsBitmap();
    int valOldColor = oldColor.valColor();
    int valNewColor = newColor.valColor();
    int total = bitmap->width() * bitmap->height();
    for (int i = 0; i < total; i++) {
        if (linearBuffer[i] == valOldColor)
            linearBuffer[i] = valNewColor;
    }
    return 0;
}


int GcanvasPainter::drawBitmapAlpha(GgraphicsBitmap* bitmap, Grect rect, int x, int y) {
    //Fix C: mismo patrón de clipping. Además, ahora sí respeta x/y como
    //offset dentro del bitmap fuente (antes leía siempre desde y=0).
    Grect orig = rect;
    orig.move(pointRect);
    Grect clipped = orig;
    clipped &= cutRect;
    if (clipped.isEmpty()) return 0;
    int srcXAdj = clipped.left() - orig.left();
    int srcYAdj = clipped.top()  - orig.top();
    Scolor32 *linearBuffer      = (Scolor32*) (canvas->getLine(clipped.top()) + clipped.left());
    Scolor32 *linerBufferOrigen = (Scolor32*) (bitmap->getLine(y + srcYAdj) + (x + srcXAdj));
    int canvasWidth  = canvas->width();
    int bitmapWidth  = bitmap->width();
    int clippedWidth  = clipped.width();
    int clippedHeight = clipped.height();
    for (int i = 0; i < clippedHeight; i++) {
        for (int j = 0; j < clippedWidth; j++)
            if (linerBufferOrigen[j].a != 0x0)
                linearBuffer[j] = linerBufferOrigen[j];
        linearBuffer      += canvasWidth;
        linerBufferOrigen += bitmapWidth;
    }
    return 0;
}

int GcanvasPainter::drawBitmap(GgraphicsBitmap* bitmap, Grect rect) {
    drawBitmap(bitmap, rect, 0, 0);
    return 0;
}

int GcanvasPainter::drawText(Grect rect, int margin, Gfont *font, string text, Gcolor color, int textAlignment) {
    Grect newRect = rect;
    newRect.move(pointRect);

    if (newRect.isEmpty()) return 0;
    int maxWidth = (text.Lenght() - 1) * (font->width + font->spaceSeparator);
    Grect rectAlign = newRect;
    rectAlign.setheight(font->height);
    if (maxWidth < rectAlign.width()) rectAlign.setwidth(maxWidth);

    switch (textAlignment) {
        case talignCenter:
            rectAlign.alignCenter(newRect);
            break;
        case talignCenterTop:
            rectAlign.alignCenterVertical(newRect);
            break;
        case talignCenterBottom:
            rectAlign.alignBottom(newRect);
            rectAlign.alignCenterHorizontal(newRect);
            break;
        default:
            break;
    }
    newRect &= cutRect;

    //Fix E: se elimino el flag `wordWrap` (nunca se seteaba a true) y la
    //rama de wrap. Loop simple: pinta hasta cwidth chars o fin de string.
    char *ptr = text.c_str();
    int spaceSeparator = font->spaceSeparator;
    int cwidth = text.Lenght();  //iputc clipea individualmente cada char
    int px = rectAlign.x() + margin;
    int py = rectAlign.y();
    for (int x = 0; x < cwidth && *ptr; x++, ptr++) {
        iputc(px, py, color, *font, *ptr);
        px += font->width + spaceSeparator;
    }
    return 0;
}

int GcanvasPainter::drawGlyp(Grect rect, int margin, Gfont* font, char car, Gcolor color) {
    //Aplica pointRect: iputc trabaja en coords de canvas, no locales.
    iputc(rect.x() + margin + pointRect.x(),
          rect.top()        + pointRect.y(),
          color, *font, car);
    return 0;
}

void GcanvasPainter::iputc(int x, int y, Gcolor &color, Gfont &font, const char c) {
    //Fix F: clipping vs cutRect antes del loop — antes escribía fuera si
    //el glyph se salía. Se conserva la semantica de bits (k = width..1,
    //bit 0 sin usar) que asume el formato de fuentes actual.
    int x0 = max(x, cutRect.left());
    int y0 = max(y, cutRect.top());
    int x1 = min(x + font.width,  cutRect.right() + 1);
    int y1 = min(y + font.height, cutRect.bottom() + 1);
    if (x0 >= x1 || y0 >= y1) return;
    int newColor    = color.valColor() | 0xFF000000;
    int canvasWidth = canvas->width();
    int *linearBuffer = canvas->getLine(y0) + x0;
    int *fontMap      = &font.linearBuffer[c * font.height];
    int dx    = x0 - x;
    int visW  = x1 - x0;
    int visH  = y1 - y0;
    int rowOff = y0 - y;
    for (int i = 0; i < visH; i++) {
        int row = fontMap[rowOff + i];
        //Fila vacia: ningun pixel se pinta (this iputc es transparent),
        //salto directo el loop interno.
        if (row != 0) {
            //Mascara rodante: evita calcular (1 << k) por pixel.
            int mask = 1 << (font.width - dx);
            for (int j = 0; j < visW; j++, mask >>= 1) {
                if (row & mask)
                    linearBuffer[j] = newColor;
            }
        }
        linearBuffer += canvasWidth;
    }
}

void GcanvasPainter::iputc(int x, int y, Gcolor &fontColor, Gcolor &backGroundColor, Gfont& font, const char c) {
    //Fix F + G: bounds check y j < font.width (antes iteraba <=, escribia
    //una columna extra fuera del glyph — inconsistente con la overload
    //2-arg y con lo que espera el ctor de GgraphicsBitmap).
    int x0 = max(x, cutRect.left());
    int y0 = max(y, cutRect.top());
    int x1 = min(x + font.width,  cutRect.right() + 1);
    int y1 = min(y + font.height, cutRect.bottom() + 1);
    if (x0 >= x1 || y0 >= y1) return;
    int fColor = fontColor.valColor()       | 0xFF000000;
    int bColor = backGroundColor.valColor() | 0xFF000000;
    int canvasWidth = canvas->width();
    int *linearBuffer = canvas->getLine(y0) + x0;
    int *fontMap      = &font.linearBuffer[c * font.height];
    int dx    = x0 - x;
    int visW  = x1 - x0;
    int visH  = y1 - y0;
    int rowOff = y0 - y;
    for (int i = 0; i < visH; i++) {
        int row = fontMap[rowOff + i];
        if (row == 0) {
            //Fila vacia: todo background — fastFill32 en un shot.
            fastFill32((u32*) linearBuffer, (u32) bColor, (u32) visW);
        } else {
            int mask = 1 << (font.width - dx);
            for (int j = 0; j < visW; j++, mask >>= 1) {
                linearBuffer[j] = (row & mask) ? fColor : bColor;
            }
        }
        linearBuffer += canvasWidth;
    }
}

int GcanvasPainter::backgroundColor(Gcolor color) {
    //Fuerza alpha=0xFF (mismo motivo que drawRect).
    int newColor = color.valColor() | 0xFF000000;
    int *linearBuffer = (int*)canvas->data();
    int size = canvas->width() * canvas->height();
    fastFill32((u32*) linearBuffer, (u32) newColor, (u32) size);
    return 0;
}

int GcanvasPainter::copyBitmap(GgraphicsBitmap* bitmap) {
    //Naming: `dst` = canvas propio, `src` = bitmap arg (importar bitmap al
    //canvas). Copia bounded al min de las dos áreas para evitar OOB.
    int *dst = (int*)canvas->data();
    int *src = bitmap->getGraphicsBitmap();
    int canvasSize = canvas->width() * canvas->height();
    int bitmapSize = bitmap->width() * bitmap->height();
    int size = canvasSize < bitmapSize ? canvasSize : bitmapSize;
    fastCopy((u32*) dst, (u32*) src, (u32) size);
    return 0;
}

void GcanvasPainter::setCanvasRect(const Grect& rect) {
    cutRect = rect;
    cutRect &= Grect(0, 0, canvas->width(), canvas->height());
}

GcanvasPainter::~GcanvasPainter() {

}
