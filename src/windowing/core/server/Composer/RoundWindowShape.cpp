#include "RoundWindowShape.h"

RoundWindowShape::RoundWindowShape(int radius)
    : _rows(nullptr), _cachedW(0), _cachedH(0) {
    _radius = radius;
    if (_radius < 0)          _radius = 0;
    if (_radius > MAX_RADIUS) _radius = MAX_RADIUS;
    //Para cada fila y en [0, radius) cuenta los pixels que caen FUERA
    //del cuarto de circulo centrado en (r-1, r-1). Mismo criterio que el
    //viejo `maskTopCorners`.
    int rr = _radius * _radius;
    for (int y = 0; y < _radius; y++) {
        int dy  = (_radius - 1) - y;
        int dy2 = dy * dy;
        int cut = 0;
        for (int x = 0; x < _radius; x++) {
            int dx = (_radius - 1) - x;
            if (dx * dx + dy2 > rr) cut++;
        }
        _lut[y] = cut;
    }
}

RoundWindowShape::~RoundWindowShape() {
    delete[] _rows;
}

void RoundWindowShape::precompute(int width, int height) {
    if (_cachedW == width && _cachedH == height) return;
    delete[] _rows;
    _rows = new ShapeRow[height];
    for (int y = 0; y < height; y++) {
        _rows[y].left  = rowLeftCut (y, width, height);
        _rows[y].right = rowRightCut(y, width, height);
    }
    _cachedW = width;
    _cachedH = height;
}

bool RoundWindowShape::contains(int x, int y, int w, int h) const {
    if (_radius == 0) return true;
    if (x < 0 || y < 0 || x >= w || y >= h) return false;
    //Fila del top corner
    if (y < _radius) {
        int cut = _lut[y];
        return x >= cut && x < w - cut;
    }
    //Fila del bottom corner (mirror sobre el LUT)
    if (y >= h - _radius) {
        int cut = _lut[h - 1 - y];
        return x >= cut && x < w - cut;
    }
    //Filas centrales — cualquier x dentro del rect vale.
    return true;
}

int RoundWindowShape::rowLeftCut(int y, int w, int h) const {
    if (_radius == 0)          return 0;
    if (y < _radius)           return _lut[y];
    if (y >= h - _radius)      return _lut[h - 1 - y];
    return 0;
}

int RoundWindowShape::rowRightCut(int y, int w, int h) const {
    //LUT es simetrico L/R para round shape — misma respuesta.
    return rowLeftCut(y, w, h);
}
