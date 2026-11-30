#include "CursorComposer.h"
#include "../Services/themes/ICursorTheme.h"

CursorComposer::CursorComposer(ICursorTheme* theme) {
    _theme    = theme;
    _cursor   = _theme->cursor(ctArrow);
    _type     = ctArrow;
    _dx = _dy = 0;
    _posY     = 0;
    _screenW  = 0;
    _screenH  = 0;
    //Sin lock interno — g_stateMutex del server serializa todas las mutaciones.
}

CursorComposer::~CursorComposer() {}

void CursorComposer::setBounds(int w, int h) {
    _screenW = w;
    _screenH = h;
    if (_dx > _screenW) _dx = _screenW;
    if (_dy > _screenH) _dy = _screenH;
    _posY = _screenH - _dy;
}

void CursorComposer::moveCursor(int x, int y) {
    _dx += x;
    _dy += y;
    if (_dx > _screenW) _dx = _screenW;
    else if (_dx < 0)   _dx = 0;
    if (_dy > _screenH) _dy = _screenH;
    else if (_dy < 0)   _dy = 0;
    _posY = _screenH - _dy;
    _curPoint.setxy(_dx, _posY);
    _cursor->areaCursor.left = _dx   + _cursor->corX;
    _cursor->areaCursor.top  = _posY + _cursor->corY;
    if (_cursor->areaCursor.left < 0) _cursor->areaCursor.left = 0;
    if (_cursor->areaCursor.top  < 0) _cursor->areaCursor.top  = 0;
}

void CursorComposer::setCursor(eCursorType t) {
    if (_type == t) return;
    _type   = t;
    _cursor = _theme->cursor(t);
    _cursor->areaCursor.left = _dx   + _cursor->corX;
    _cursor->areaCursor.top  = _posY + _cursor->corY;
    if (_cursor->areaCursor.left < 0) _cursor->areaCursor.left = 0;
    if (_cursor->areaCursor.top  < 0) _cursor->areaCursor.top  = 0;
}

Gpoint CursorComposer::cursorPosition() {
    return _curPoint;
}

CursorState CursorComposer::snapshot() {
    CursorState s;
    SvideoArea ca = _cursor->areaCursor;
    s.cursor = _cursor;
    s.rect = Grect(ca.left, ca.top, ca.width, ca.height);
    return s;
}

//Blend del sprite `state.cursor` sobre `dest` con per-pixel alpha (byte
//A del pixel del sprite). Formato del pixel: 0xAARRGGBB. Solo blend la
//interseccion entre state.rect y damageRect. Aproximacion `(x+128)>>8`.
void CursorComposer::blend(int* dest, int destStride,
                           const Grect& damageRect, const CursorState& state) {
    if (!state.cursor) return;
    Grect blit = state.rect;
    blit &= damageRect;
    if (blit.width() <= 0 || blit.height() <= 0) return;
    int srcOffX = blit.left() - state.rect.left();
    int srcOffY = blit.top()  - state.rect.top();
    int srcStride = state.rect.width();
    int* src = (int*) state.cursor->areaCursor.area + srcOffY * srcStride + srcOffX;
    int* dst = dest + blit.left() + blit.top() * destStride;
    int bw = blit.width();
    int bh = blit.height();
    for (int y = 0; y < bh; y++) {
        for (int x = 0; x < bw; x++) {
            int s = src[x];
            int a = (s >> 24) & 0xFF;
            if (a == 0) continue;
            if (a == 255) { dst[x] = s & 0x00FFFFFF; continue; }
            int d = dst[x];
            int sr = (s >> 16) & 0xFF, sg = (s >> 8) & 0xFF, sb = s & 0xFF;
            int dr = (d >> 16) & 0xFF, dg = (d >> 8) & 0xFF, db = d & 0xFF;
            int ia = 255 - a;
            int rr = (sr * a + dr * ia + 128) >> 8;
            int rg = (sg * a + dg * ia + 128) >> 8;
            int rb = (sb * a + db * ia + 128) >> 8;
            dst[x] = (rr << 16) | (rg << 8) | rb;
        }
        src += srcStride;
        dst += destStride;
    }
}
