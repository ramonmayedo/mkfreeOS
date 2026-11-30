#include <text/textcursor.h>
#include <text/itextsurface.h>

TextCursor::TextCursor(ITextSurface* surface)
    : _surface(surface), _col(0), _row(0), _visible(false) {}

void TextCursor::set(int col, int absRow) {
    _col = col; _row = absRow;
    clamp();
}

void TextCursor::move(int dCol, int dRow) {
    _col += dCol; _row += dRow;
    clamp();
}

void TextCursor::advance() {
    _col++;
    if (_surface && _col >= _surface->cols()) { _col = 0; _row++; }
    clamp();
}

void TextCursor::newline() {
    _col = 0; _row++;
    clamp();
}

void TextCursor::shiftBy(int n) {
    _row -= n;
    if (_row < 0) _row = 0;
}

void TextCursor::clamp() {
    if (_col < 0) _col = 0;
    if (_row < 0) _row = 0;
    if (!_surface) return;
    if (_col >= _surface->cols()) _col = _surface->cols() - 1;
    //Extender surface si row sale del bottom.
    while (_row >= _surface->totalRows()) _surface->appendLine();
}
