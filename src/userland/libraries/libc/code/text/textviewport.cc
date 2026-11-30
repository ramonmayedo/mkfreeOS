#include <text/textviewport.h>
#include <text/itextsurface.h>

TextViewport::TextViewport(ITextSurface* surface, int cols, int rows)
    : _surface(surface), _cols(cols), _rows(rows), _offsetRow(0) {}

void TextViewport::markVisibleDirty() {
    if (!_surface) return;
    int last = _offsetRow + _rows;
    int total = _surface->totalRows();
    if (last > total) last = total;
    for (int r = _offsetRow; r < last; r++) _surface->markLineDirty(r);
}

void TextViewport::resize(int cols, int rows) {
    _cols = cols; _rows = rows;
    if (!_surface) return;
    int maxOffset = _surface->totalRows() - _rows;
    if (maxOffset < 0) maxOffset = 0;
    if (_offsetRow > maxOffset) _offsetRow = maxOffset;
    markVisibleDirty();   //siempre — el layout viewport cambio de tamano
}

void TextViewport::scrollBy(int lines) {
    if (!_surface) return;
    int oldOffset = _offsetRow;
    _offsetRow += lines;
    if (_offsetRow < 0) _offsetRow = 0;
    int max = _surface->totalRows() - _rows;
    if (max < 0) max = 0;
    if (_offsetRow > max) _offsetRow = max;
    if (_offsetRow != oldOffset) markVisibleDirty();
}

void TextViewport::snapToBottom() {
    if (!_surface) return;
    int oldOffset = _offsetRow;
    _offsetRow = _surface->totalRows() - _rows;
    if (_offsetRow < 0) _offsetRow = 0;
    if (_offsetRow != oldOffset) markVisibleDirty();
}

void TextViewport::ensureVisible(int absRow) {
    if (contains(absRow)) return;
    int oldOffset = _offsetRow;
    if (absRow >= _offsetRow + _rows) {
        _offsetRow = absRow - _rows + 1;
    } else {
        _offsetRow = absRow;
    }
    if (_offsetRow < 0) _offsetRow = 0;
    if (_surface) {
        int max = _surface->totalRows() - _rows;
        if (max < 0) max = 0;
        if (_offsetRow > max) _offsetRow = max;
    }
    if (_offsetRow != oldOffset) markVisibleDirty();
}

void TextViewport::shiftBy(int n) {
    int oldOffset = _offsetRow;
    _offsetRow -= n;
    if (_offsetRow < 0) _offsetRow = 0;
    if (_offsetRow != oldOffset) markVisibleDirty();
}
