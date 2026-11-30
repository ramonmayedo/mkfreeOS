#include "TextConsoleRenderer.h"
#include "../../../contracts/devices/IVideoDevice.h"

TextConsoleRenderer::TextConsoleRenderer()
  : cursorX(0), cursorY(0),
    fontWidth(8), fontHeight(16),
    curFg(0xFFFFFF), curBg(0x0), font(0),
    winLeft(0), winTop(0), winRight(0), winBottom(0),
    cursorType(1) {}

void TextConsoleRenderer::initialize() {}

void TextConsoleRenderer::setColor(u32 fg, u32 bg) { curFg = fg; curBg = bg; }

//La ventana default cubre toda la pantalla, pero el ancho/alto se conocen
//solo tras tener un IVideoDevice valido. Se inicializa perezosamente aqui.
void TextConsoleRenderer::ensureWindow(IVideoDevice* video) {
    if (winRight != 0 || winBottom != 0) return;
    if (!video) return;
    VideoEntry* e = video->getEntry();
    if (!e || e->kind != VIDEO_GRAPHIC) return;
    u32 cols = e->width  / fontWidth;
    u32 rows = e->height / fontHeight;
    winLeft = 0; winTop = 0;
    winRight  = (cols > 0) ? cols - 1 : 0;
    winBottom = (rows > 0) ? rows - 1 : 0;
}

void TextConsoleRenderer::gotoXY(u32 x, u32 y) {
    //x/y son *relativos a la ventana activa*. Clampeamos dentro del rectangulo.
    u32 winW = winRight  - winLeft + 1;
    u32 winH = winBottom - winTop  + 1;
    if (winRight == 0 && winBottom == 0) { cursorX = x; cursorY = y; return; }
    if (x >= winW) x = winW - 1;
    if (y >= winH) y = winH - 1;
    cursorX = winLeft + x;
    cursorY = winTop  + y;
}

void TextConsoleRenderer::setWindow(IVideoDevice* video, u32 l, u32 t, u32 r, u32 b) {
    ensureWindow(video);
    //Rectangulo vacio o invertido → ignorar.
    if (r < l || b < t) return;
    winLeft = l; winTop = t; winRight = r; winBottom = b;
    //Reposicionar cursor en la esquina de la ventana (DOS).
    cursorX = winLeft;
    cursorY = winTop;
}

void TextConsoleRenderer::putc(IVideoDevice* video, char c, u32 fg, u32 bg) {
    if (!video) return;
    VideoEntry* e = video->getEntry();
    if (!e || e->kind != VIDEO_GRAPHIC || e->framebuffer == 0) return;
    ensureWindow(video);

    switch (c) {
        case '\n':
            cursorX = winLeft;
            cursorY++;
            break;
        case '\r':
            cursorX = winLeft;
            return;
        case '\b':
            if (cursorX > winLeft) cursorX--;
            drawGlyph(video, cursorX * fontWidth, cursorY * fontHeight, ' ', fg, bg);
            break;
        default:
            drawGlyph(video, cursorX * fontWidth, cursorY * fontHeight, c, fg, bg);
            cursorX++;
            if (cursorX > winRight) { cursorX = winLeft; cursorY++; }
            break;
    }
    if (cursorY > winBottom) {
        scrollWindowUp(video, winTop);
        cursorY = winBottom;
    }
}

//Clear completo del framebuffer. Mantenido para el path append() kernel-side
//que aun no distingue ventana (kprintf de arranque no debe respetarla).
void TextConsoleRenderer::clear(IVideoDevice* video) {
    if (!video) return;
    VideoEntry* e = video->getEntry();
    if (!e || e->framebuffer == 0) return;
    u32* fb = (u32*) e->framebuffer;
    u32  count = (e->pitch / 4) * e->height;
    for (u32 i = 0; i < count; i++) fb[i] = curBg;
    cursorX = 0;
    cursorY = 0;
}

//clrscr en semantica DOS: solo limpia el rectangulo de la ventana activa.
void TextConsoleRenderer::clearWindow(IVideoDevice* video) {
    ensureWindow(video);
    fillRect(video, winLeft, winTop, winRight, winBottom, curBg);
    cursorX = winLeft;
    cursorY = winTop;
}

void TextConsoleRenderer::clearEOL(IVideoDevice* video) {
    ensureWindow(video);
    if (cursorY < winTop || cursorY > winBottom) return;
    fillRect(video, cursorX, cursorY, winRight, cursorY, curBg);
}

void TextConsoleRenderer::delLine(IVideoDevice* video) {
    ensureWindow(video);
    if (cursorY < winTop || cursorY > winBottom) return;
    scrollWindowUp(video, cursorY);
}

void TextConsoleRenderer::insLine(IVideoDevice* video) {
    ensureWindow(video);
    if (cursorY < winTop || cursorY > winBottom) return;
    scrollWindowDown(video, cursorY);
}

//Scroll de pantalla completa — usado por kprintf de arranque. El path DOS-style
//pasa por scrollWindowUp/Down.
void TextConsoleRenderer::scroll(IVideoDevice* video, int lines) {
    if (!video || lines <= 0) return;
    VideoEntry* e = video->getEntry();
    if (!e || e->framebuffer == 0) return;
    ensureWindow(video);
    //Si la ventana cubre toda la pantalla, ruta rapida legacy (memmove del fb).
    u32 cols = e->width  / fontWidth;
    u32 rows = e->height / fontHeight;
    if (winLeft == 0 && winTop == 0 && winRight == cols - 1 && winBottom == rows - 1) {
        u32* fb     = (u32*) e->framebuffer;
        u32  stride = e->pitch / 4;
        u32  shift  = (u32) lines * fontHeight * stride;
        u32  total  = stride * e->height;
        if (shift >= total) { clear(video); return; }
        for (u32 i = 0; i + shift < total; i++) fb[i] = fb[i + shift];
        for (u32 i = total - shift; i < total; i++) fb[i] = curBg;
        return;
    }
    //Ventana parcial: scrolleamos <lines> veces desde winTop.
    for (int n = 0; n < lines; n++) scrollWindowUp(video, winTop);
}

//---- helpers privados ------------------------------------------------------

void TextConsoleRenderer::fillRect(IVideoDevice* video,
                                   u32 cx0, u32 cy0, u32 cx1, u32 cy1, u32 color) {
    if (!video) return;
    VideoEntry* e = video->getEntry();
    if (!e || e->framebuffer == 0) return;
    u32* fb     = (u32*) e->framebuffer;
    u32  stride = e->pitch / 4;
    u32 px0 = cx0 * fontWidth,  py0 = cy0 * fontHeight;
    u32 px1 = (cx1 + 1) * fontWidth, py1 = (cy1 + 1) * fontHeight;
    for (u32 y = py0; y < py1 && y < e->height; y++) {
        u32 base = y * stride;
        for (u32 x = px0; x < px1 && x < e->width; x++)
            fb[base + x] = color;
    }
}

//Sube las filas [fromRow+1..winBottom] una posicion, deja la ultima en blanco.
void TextConsoleRenderer::scrollWindowUp(IVideoDevice* video, u32 fromRow) {
    if (!video) return;
    VideoEntry* e = video->getEntry();
    if (!e || e->framebuffer == 0) return;
    u32* fb     = (u32*) e->framebuffer;
    u32  stride = e->pitch / 4;
    u32 xStart  = winLeft  * fontWidth;
    u32 xEnd    = (winRight + 1) * fontWidth;
    for (u32 row = fromRow; row < winBottom; row++) {
        u32 yDst = row * fontHeight;
        u32 ySrc = (row + 1) * fontHeight;
        for (u32 dy = 0; dy < fontHeight; dy++) {
            u32 dstBase = (yDst + dy) * stride;
            u32 srcBase = (ySrc + dy) * stride;
            for (u32 x = xStart; x < xEnd && x < e->width; x++)
                fb[dstBase + x] = fb[srcBase + x];
        }
    }
    fillRect(video, winLeft, winBottom, winRight, winBottom, curBg);
}

//Baja las filas [fromRow..winBottom-1] una posicion, deja fromRow en blanco.
void TextConsoleRenderer::scrollWindowDown(IVideoDevice* video, u32 fromRow) {
    if (!video) return;
    VideoEntry* e = video->getEntry();
    if (!e || e->framebuffer == 0) return;
    u32* fb     = (u32*) e->framebuffer;
    u32  stride = e->pitch / 4;
    u32 xStart  = winLeft  * fontWidth;
    u32 xEnd    = (winRight + 1) * fontWidth;
    for (u32 row = winBottom; row > fromRow; row--) {
        u32 yDst = row * fontHeight;
        u32 ySrc = (row - 1) * fontHeight;
        for (u32 dy = 0; dy < fontHeight; dy++) {
            u32 dstBase = (yDst + dy) * stride;
            u32 srcBase = (ySrc + dy) * stride;
            for (u32 x = xStart; x < xEnd && x < e->width; x++)
                fb[dstBase + x] = fb[srcBase + x];
        }
    }
    fillRect(video, winLeft, fromRow, winRight, fromRow, curBg);
}

void TextConsoleRenderer::drawGlyph(IVideoDevice* video, u32 px, u32 py,
                                     char c, u32 fg, u32 bg) {
    if (!font) return;
    VideoEntry* e = video->getEntry();
    u32* fb     = (u32*) e->framebuffer;
    u32  stride = e->pitch / 4;
    //Bit layout compatible con Cgraphics::putc original: 16 bytes/glyph,
    //bit (fontWidth - i) del byte j = pixel (i, j).
    for (u32 j = 0; j < fontHeight; j++) {
        u8 row = font[j + ((u8) c) * 16];
        for (u32 i = 0; i < fontWidth; i++) {
            u32 mask = ((row >> (fontWidth - i)) & 1);
            fb[(py + j) * stride + (px + i)] = mask ? fg : bg;
        }
    }
}
