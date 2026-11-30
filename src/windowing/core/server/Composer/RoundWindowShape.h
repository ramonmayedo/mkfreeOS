#ifndef ROUNDWINDOWSHAPE_H
#define ROUNDWINDOWSHAPE_H
#include "../Services/interface/IWindowShape.h"

//Shape de ventana con las 4 esquinas redondeadas (cuarto de circulo del
//mismo radio). Precomputa un LUT `_lut[y]` con la cantidad de pixels
//cortados en la fila y (0 = fila mas externa del corner, radius-1 = fila
//mas interna). El LUT sirve para ambas mitades (top y bottom por simetria).
//`precompute(w, h)` materializa una tabla ShapeRow[h] indexable directamente
//sin virtual ni branches por region.
class RoundWindowShape : public IWindowShape {
public:
    RoundWindowShape(int radius);
    ~RoundWindowShape();
    bool            contains   (int x, int y, int w, int h) const override;
    int             rowLeftCut (int y, int w, int h)         const override;
    int             rowRightCut(int y, int w, int h)         const override;
    void            precompute (int width, int height)             override;
    const ShapeRow* rows()                               const override { return _rows; }
private:
    static const int MAX_RADIUS = 32;
    int       _radius;
    int       _lut[MAX_RADIUS];
    ShapeRow* _rows;
    int       _cachedW, _cachedH;
};

#endif
