#ifndef RECTWINDOWSHAPE_H
#define RECTWINDOWSHAPE_H
#include "../Services/interface/IWindowShape.h"

//Shape rectangular (todo pixel dentro del rect es "in"). Se usa para
//ventanas maximizadas (donde no queremos redondeo) o cuando un tema
//declare bordes cuadrados.
class RectWindowShape : public IWindowShape {
public:
    RectWindowShape() : _rows(nullptr), _cachedH(0) {}
    ~RectWindowShape() { delete[] _rows; }
    bool            contains  (int, int, int, int) const override { return true; }
    void            precompute(int width, int height)     override;
    const ShapeRow* rows()                 const override { return _rows; }
private:
    ShapeRow* _rows;
    int       _cachedH;
};

#endif
