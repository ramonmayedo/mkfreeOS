#include "iconlayout.h"
#include "../../basics/templates.h"

IconLayout::IconLayout(int cellWidth, int cellHeight, int viewportWidth)
    : _cellWidth (cellWidth  > 0 ? cellWidth  : 80),
      _cellHeight(cellHeight > 0 ? cellHeight : 72),
      _viewportWidth(viewportWidth),
      _cols(1) {
    if (viewportWidth > 0)
        _cols = max(1, viewportWidth / _cellWidth);
}

void IconLayout::build(int /*itemCount*/, int viewportWidth, Gfont* /*font*/) {
    if (viewportWidth > 0) {
        _viewportWidth = viewportWidth;
        _cols = max(1, viewportWidth / _cellWidth);
    }
}

Gsize IconLayout::contentSize(int itemCount) const {
    if (itemCount <= 0) return Gsize(_viewportWidth, _cellHeight);
    int rows = (itemCount + _cols - 1) / _cols;
    return Gsize(_cols * _cellWidth, rows * _cellHeight);
}

Grect IconLayout::itemRect(int index) const {
    int col = index % _cols;
    int row = index / _cols;
    return Grect(col * _cellWidth, row * _cellHeight, _cellWidth, _cellHeight);
}

void IconLayout::visibleRange(const Grect& damage, int itemCount,
                              int* first, int* last) const {
    if (_cellHeight <= 0 || _cols <= 0 || itemCount <= 0) {
        *first = 0; *last = -1; return;
    }
    int firstRow = damage.y() / _cellHeight;
    int lastRow  = (damage.bottom() + _cellHeight - 1) / _cellHeight;
    *first = firstRow * _cols;
    *last  = (lastRow + 1) * _cols - 1;
    if (*first < 0)          *first = 0;
    if (*last  >= itemCount) *last  = itemCount - 1;
}

int IconLayout::hitTest(int x, int y, int itemCount) const {
    if (_cellWidth <= 0 || _cellHeight <= 0 || _cols <= 0) return -1;
    int col = x / _cellWidth;
    int row = y / _cellHeight;
    if (col < 0 || col >= _cols) return -1;
    int idx = row * _cols + col;
    if (idx < 0 || idx >= itemCount) return -1;
    return idx;
}
