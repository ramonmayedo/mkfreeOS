#include "terminalrenderer.h"
#include <text/itextsurface.h>
#include <text/itextviewport.h>
#include <text/textcursor.h>
#include "terminal.h"
#include <stdio.h>

TerminalRenderer::TerminalRenderer(ITerminalRenderer* backend)
    : _backend(backend),
      _buffer(0), _width(0), _height(0), _stride(0),
      _glyphs(0), _fontW(0), _fontH(0), _fontSep(2), _fontCount(0),
      _pxDirtyX1(0), _pxDirtyY1(0), _pxDirtyX2(0), _pxDirtyY2(0),
      _pxIsDirty(false),
      _cursorPainted(false), _cursorPaintCol(0), _cursorPaintRow(0) {}

TerminalRenderer::~TerminalRenderer() {
    if (_glyphs) delete[] _glyphs;
}

int TerminalRenderer::init(int w, int h, int stride) {
    _width = w; _height = h; _stride = (stride < 0) ? w : stride;
    _buffer = _backend->initialize(w, h);
    return _buffer ? 0 : -1;
}

int TerminalRenderer::loadFont(const char* path) {
    FILE* f = fopen(path, "r");
    if (!f) return -1;
    FontHeader h;
    fread(&h, sizeof(h), 1, f);
    _fontW = h.width; _fontH = h.height; _fontCount = h.countChar; _fontSep = 2;
    int byteXwidth = (_fontW / 8) < 1 ? 1 : _fontW / 8;
    fseek(f, 256, SEEK_SET);
    int rawSize = _fontH * _fontCount * byteXwidth;
    char* raw = new char[rawSize];
    fread(raw, rawSize, 1, f);
    if (_glyphs) delete[] _glyphs;
    _glyphs = new int[_fontH * _fontCount];
    if (byteXwidth == 1)
        for (int i = 0; i < _fontH * _fontCount; i++) _glyphs[i] = (unsigned char) raw[i];
    else {
        unsigned short* r16 = (unsigned short*) raw;
        for (int i = 0; i < _fontH * _fontCount; i++) _glyphs[i] = r16[i];
    }
    delete[] raw;
    fclose(f);
    return 0;
}

int TerminalRenderer::computeCols() const { return _fontW > 0 ? _width  / (_fontW + _fontSep) : 0; }
int TerminalRenderer::computeRows() const { return _fontH > 0 ? _height / _fontH               : 0; }

void TerminalRenderer::setSize(int w, int h, int stride) {
    _width = w; _height = h; _stride = (stride < 0) ? w : stride;
    _buffer = _backend->initialize(w, h);
    _cursorPainted = false;
}

void TerminalRenderer::backgroundFill(int color) {
    if (!_buffer) return;
    for (int y = 0; y < _height; y++)
        for (int x = 0; x < _width; x++)
            _buffer[y * _stride + x] = color;
    markPixelDirty(0, 0, _width, _height);
}

void TerminalRenderer::drawGlyph(int px, int py, char ch, int fg, int bg) {
    if (!_buffer || !_glyphs) return;
    unsigned char uc = (unsigned char) ch;
    if ((int) uc >= _fontCount) uc = '?';
    int* grow = &_glyphs[(int) uc * _fontH];
    for (int y = 0; y < _fontH; y++) {
        int bits = grow[y];
        int pyy = py + y;
        if (pyy >= _height) break;
        for (int x = 0; x < _fontW; x++) {
            int pxx = px + x;
            if (pxx >= _width) break;
            _buffer[pyy * _stride + pxx] = (bits & (1 << (_fontW - 1 - x))) ? fg : bg;
        }
    }
}

void TerminalRenderer::rasterizeLine(ITextSurface* surface, int absRow, int viewRow) {
    if (!surface || _fontW == 0 || _fontH == 0) return;
    int py = viewRow * _fontH;
    int cols = surface->cols();
    int maxCols = computeCols();
    if (cols > maxCols) cols = maxCols;
    for (int c = 0; c < cols; c++) {
        TextCell& cell = surface->at(absRow, c);
        drawGlyph(c * (_fontW + _fontSep), py, cell.ch, cell.fg, cell.bg);
    }
    markPixelDirty(0, py, _width, _fontH);
}

void TerminalRenderer::xorCursorAt(int viewCol, int viewRow) {
    if (!_buffer || _fontW == 0 || _fontH == 0) return;
    int px = viewCol * (_fontW + _fontSep);
    int py = viewRow * _fontH;
    int barH = (_fontH >= 2) ? 2 : 1;
    int y0   = _fontH - barH;
    for (int y = y0; y < _fontH; y++) {
        int pyy = py + y;
        if (pyy >= _height) break;
        for (int x = 0; x < _fontW; x++) {
            int pxx = px + x;
            if (pxx >= _width) break;
            _buffer[pyy * _stride + pxx] ^= 0x00FFFFFF;
        }
    }
    markPixelDirty(px, py + y0, _fontW, barH);
}

void TerminalRenderer::syncCursor(ITextViewport* viewport, TextCursor* cursor) {
    bool inView = viewport->contains(cursor->row());
    bool wantsOn = cursor->visible() && inView;
    int  col = wantsOn ? cursor->col()                        : -1;
    int  row = wantsOn ? cursor->row() - viewport->offsetRow(): -1;
    if (_cursorPainted == wantsOn && (!wantsOn ||
        (col == _cursorPaintCol && row == _cursorPaintRow))) return;
    if (_cursorPainted) {
        xorCursorAt(_cursorPaintCol, _cursorPaintRow);
        _cursorPainted = false;
    }
    if (wantsOn) {
        xorCursorAt(col, row);
        _cursorPainted = true; _cursorPaintCol = col; _cursorPaintRow = row;
    }
}

void TerminalRenderer::render(ITextSurface* surface, ITextViewport* viewport, TextCursor* cursor) {
    if (!surface || !viewport || !cursor) return;
    int off   = viewport->offsetRow();
    int rows  = viewport->visibleRows();
    int total = surface->totalRows();
    bool anyDirty = false;
    for (int vr = 0; vr < rows; vr++) {
        int absRow = off + vr;
        if (absRow >= 0 && absRow < total && surface->isLineDirty(absRow)) {
            anyDirty = true; break;
        }
    }
    bool inView  = viewport->contains(cursor->row());
    bool wantsOn = cursor->visible() && inView;
    int  curCol  = wantsOn ? cursor->col()             : -1;
    int  curRow  = wantsOn ? cursor->row() - off       : -1;
    bool cursorChanged = (_cursorPainted != wantsOn) ||
        (_cursorPainted && (curCol != _cursorPaintCol || curRow != _cursorPaintRow));
    if (!anyDirty && !cursorChanged) return;

    if (_cursorPainted) {
        xorCursorAt(_cursorPaintCol, _cursorPaintRow);
        _cursorPainted = false;
    }
    for (int vr = 0; vr < rows; vr++) {
        int absRow = off + vr;
        if (absRow < 0 || absRow >= total) continue;
        if (surface->isLineDirty(absRow)) rasterizeLine(surface, absRow, vr);
    }
    surface->clearAllDirty();
    if (wantsOn) {
        xorCursorAt(curCol, curRow);
        _cursorPainted = true; _cursorPaintCol = curCol; _cursorPaintRow = curRow;
    }
    flushPixelDirty();
}

void TerminalRenderer::redrawAll(ITextSurface* surface, ITextViewport* viewport, TextCursor* cursor) {
    if (!surface || !viewport || !cursor || !_buffer) return;
    _cursorPainted = false;
    int fillColor = 0x00101828;
    int off = viewport->offsetRow();
    if (off >= 0 && off < surface->totalRows()) fillColor = surface->at(off, 0).bg;
    for (int y = 0; y < _height; y++)
        for (int x = 0; x < _width; x++)
            _buffer[y * _stride + x] = fillColor;
    int rows = viewport->visibleRows();
    int total = surface->totalRows();
    for (int vr = 0; vr < rows; vr++) {
        int absRow = off + vr;
        if (absRow < 0 || absRow >= total) continue;
        rasterizeLine(surface, absRow, vr);
    }
    surface->clearAllDirty();
    syncCursor(viewport, cursor);
    markPixelDirty(0, 0, _width, _height);
    flushPixelDirty();
}

void TerminalRenderer::ensureCursorHidden() {
    if (_cursorPainted) {
        xorCursorAt(_cursorPaintCol, _cursorPaintRow);
        _cursorPainted = false;
    }
}

void TerminalRenderer::markPixelDirty(int x, int y, int w, int h) {
    if (w <= 0 || h <= 0) return;
    int x2 = x + w, y2 = y + h;
    if (!_pxIsDirty) {
        _pxDirtyX1 = x; _pxDirtyY1 = y; _pxDirtyX2 = x2; _pxDirtyY2 = y2;
        _pxIsDirty = true;
    } else {
        if (x  < _pxDirtyX1) _pxDirtyX1 = x;
        if (y  < _pxDirtyY1) _pxDirtyY1 = y;
        if (x2 > _pxDirtyX2) _pxDirtyX2 = x2;
        if (y2 > _pxDirtyY2) _pxDirtyY2 = y2;
    }
    if (_pxDirtyX1 < 0)       _pxDirtyX1 = 0;
    if (_pxDirtyY1 < 0)       _pxDirtyY1 = 0;
    if (_pxDirtyX2 > _width)  _pxDirtyX2 = _width;
    if (_pxDirtyY2 > _height) _pxDirtyY2 = _height;
}

void TerminalRenderer::flushPixelDirty() {
    if (!_pxIsDirty) return;
    int x = _pxDirtyX1, y = _pxDirtyY1;
    int w = _pxDirtyX2 - _pxDirtyX1, h = _pxDirtyY2 - _pxDirtyY1;
    _pxIsDirty = false;
    _backend->flush(x, y, w, h);
}
