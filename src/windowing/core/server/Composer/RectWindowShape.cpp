#include "RectWindowShape.h"

void RectWindowShape::precompute(int width, int height) {
    if (height == _cachedH) return;
    delete[] _rows;
    _rows = new ShapeRow[height];
    for (int i = 0; i < height; i++) { _rows[i].left = 0; _rows[i].right = 0; }
    _cachedH = height;
}
