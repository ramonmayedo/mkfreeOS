#ifndef GSCROLLBAR_H
#define GSCROLLBAR_H
#include "../core/gcontrol.h"
#include "../../basics/iconfont.h"

class Gfont;

class GScrollBar : public GControl {
public:
    enum Orientation { Vertical, Horizontal };
    enum Part {
        PartNone, PartStartButton, PartEndButton,
        PartThumb, PartTrackBefore, PartTrackAfter
    };

    GScrollBar(int x, int y, int w, int h, Orientation orient = Vertical);

    void setMinimum (int v);
    void setMaximum (int v);
    void setPageSize(int v);   //fuerza v >= 1 internamente
    void setValue   (int v);
    int  minimum()   const { return _min; }
    int  maximum()   const { return _max; }
    int  pageSize()  const { return _pageSize; }
    int  value()     const { return _value; }
    int  thickness() const { return _thickness; }

    Orientation orientation() const { return _orientation; }
    Part        pressedPart() const { return _pressedPart; }

    Gfont* arrowFont() const { return &GiconFont::instance(); }

    Gsize preferredSize() const override;
    void  onPaint      (PaintContext& ctx) override;
    bool  onMouseDown  (int x, int y)     override;
    bool  onMouseMove  (int x, int y)     override;
    bool  onMouseUp    (int x, int y)     override;
    bool  onKeyDown    (int key)          override;
    bool  onMouseWheel (int delta)        override;
    void  onFocus      ()                 override;
    void  onBlur       ()                 override;

    WidgetCallback* valueChanged = 0;

    Grect thumbRect() const;

private:
    int         _min, _max, _pageSize, _value;
    Orientation _orientation;
    Part        _pressedPart;
    bool        _thumbDragging;
    int         _thumbDragOffset;
    int         _thickness;       //actualizado desde ctx.theme al inicio de cada onPaint
    int         _minThumbSize;    //actualizado desde ctx.theme al inicio de cada onPaint

    int  trackLen() const;
    void clampAndSet(int v);
};

#endif
