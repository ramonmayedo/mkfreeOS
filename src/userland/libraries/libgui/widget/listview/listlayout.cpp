#include "listlayout.h"

ListLayout::ListLayout(int rowHeight, int viewportWidth)
    : _rowHeight(rowHeight > 0 ? rowHeight : 22),
      _viewportWidth(viewportWidth) {}

void ListLayout::build(int /*itemCount*/, int viewportWidth, Gfont* /*font*/) {
    if (viewportWidth > 0) _viewportWidth = viewportWidth;
}

Gsize ListLayout::contentSize(int itemCount) const {
    int h = itemCount * _rowHeight;
    return Gsize(_viewportWidth, h > 0 ? h : _rowHeight);
}

Grect ListLayout::itemRect(int index) const {
    return Grect(0, index * _rowHeight, _viewportWidth, _rowHeight);
}

void ListLayout::visibleRange(const Grect& damage, int itemCount,
                              int* first, int* last) const {
    if (_rowHeight <= 0 || itemCount <= 0) { *first = 0; *last = -1; return; }
    *first = damage.y() / _rowHeight;
    *last  = (damage.bottom() + _rowHeight - 1) / _rowHeight;
    if (*first < 0)          *first = 0;
    if (*last  >= itemCount) *last  = itemCount - 1;
}

int ListLayout::hitTest(int /*x*/, int y, int itemCount) const {
    if (_rowHeight <= 0) return -1;
    int idx = y / _rowHeight;
    if (idx < 0 || idx >= itemCount) return -1;
    return idx;
}
