#include "gscrollbar.h"
#include "scrollbarrenderer.h"
#include "../core/theme.h"
#include "../core/paintcontext.h"

GScrollBar::GScrollBar(int x, int y, int w, int h, Orientation orient)
    : GControl(x, y, w, h),
      _min(0), _max(100), _pageSize(10), _value(0),
      _orientation(orient), _pressedPart(PartNone),
      _thumbDragging(false), _thumbDragOffset(0) {
    _thickness    = 14;   //valor por defecto hasta el primer pintado
    _minThumbSize = 20;
}

int GScrollBar::trackLen() const {
    int len   = (_orientation == Vertical) ? _bounds.height() : _bounds.width();
    int avail = len - 2 * _thickness;
    return (avail > 0) ? avail : 0;
}

Grect GScrollBar::thumbRect() const {
    int track = trackLen();
    if (track <= 0) return Grect(0, 0, 0, 0);
    int ps    = (_pageSize < 1) ? 1 : _pageSize;
    int range = _max - _min;
    int total = range + ps;
    int tLen, tPos;
    if (total <= 0 || range <= 0) {
        tLen = track; tPos = 0;
    } else {
        tLen = (ps * track) / total;
        if (tLen < _minThumbSize) tLen = _minThumbSize;
        if (tLen > track)         tLen = track;
        int movable = track - tLen;
        tPos = (movable > 0) ? ((_value - _min) * movable) / range : 0;
    }
    //1 px de padding en el eje transversal — evita que los bordes laterales
    //del thumb coincidan con los del widget (paso 1 del renderer pinta col 0
    //y w-1 con borderNormal). Sin este padding, los lados del cursor parecen
    //fijos al mover el thumb.
    if (_orientation == Vertical)
        return Grect(1, _thickness + tPos, _bounds.width()  - 2, tLen);
    else
        return Grect(_thickness + tPos, 1, tLen, _bounds.height() - 2);
}

void GScrollBar::clampAndSet(int v) {
    if (v < _min) v = _min;
    if (v > _max) v = _max;
    if (v == _value) return;
    _value = v;
    invalidate();
    if (valueChanged) valueChanged(this);
}

void GScrollBar::setMinimum(int v) {
    if (_min == v) return;
    _min = v;
    if (_value < _min) clampAndSet(_value);
    else invalidate();
}

void GScrollBar::setMaximum(int v) {
    if (_max == v) return;
    _max = v;
    if (_value > _max) clampAndSet(_value);
    else invalidate();
}

void GScrollBar::setPageSize(int v) {
    if (v < 1) v = 1;
    if (_pageSize == v) return;
    _pageSize = v;
    invalidate();
}

void GScrollBar::setValue(int v) {
    clampAndSet(v);
}

Gsize GScrollBar::preferredSize() const {
    return Gsize(_thickness, _thickness);
}

void GScrollBar::onPaint(PaintContext& ctx) {
    _thickness    = ctx.theme->scrollbar.thickness;
    _minThumbSize = ctx.theme->scrollbar.minThumbSize;
    ctx.widgetState = computeState();
    ScrollBarRenderer::paint(ctx, *this);
}

bool GScrollBar::onMouseDown(int x, int y) {
    requestFocus();
    int pos = (_orientation == Vertical) ? y : x;
    int len = (_orientation == Vertical) ? _bounds.height() : _bounds.width();
    int lineStep = (_pageSize > 10) ? _pageSize / 10 : 1;

    if (pos < _thickness) {
        _pressedPart = PartStartButton;
        clampAndSet(_value - lineStep);
        invalidate();
        return true;
    }
    if (pos >= len - _thickness) {
        _pressedPart = PartEndButton;
        clampAndSet(_value + lineStep);
        invalidate();
        return true;
    }

    Grect tr       = thumbRect();
    int thumbStart = (_orientation == Vertical) ? tr.y()               : tr.x();
    int thumbEnd   = (_orientation == Vertical) ? tr.y() + tr.height() : tr.x() + tr.width();

    if (pos >= thumbStart && pos < thumbEnd) {
        _pressedPart     = PartThumb;
        _thumbDragging   = true;
        _thumbDragOffset = pos - thumbStart;
    } else if (pos < thumbStart) {
        _pressedPart = PartTrackBefore;
        clampAndSet(_value - _pageSize);
    } else {
        _pressedPart = PartTrackAfter;
        clampAndSet(_value + _pageSize);
    }
    invalidate();
    return true;
}

bool GScrollBar::onMouseMove(int x, int y) {
    if (!_thumbDragging) return false;
    int t      = _thickness;
    int pos    = (_orientation == Vertical) ? y : x;
    int track  = trackLen();
    Grect tr   = thumbRect();
    int tLen   = (_orientation == Vertical) ? tr.height() : tr.width();
    int movable = track - tLen;
    int newTPos = pos - t - _thumbDragOffset;

    int range = _max - _min;
    int v;
    if (movable > 0 && range > 0) {
        if (newTPos < 0)       newTPos = 0;
        if (newTPos > movable) newTPos = movable;
        v = _min + (newTPos * range) / movable;
    } else {
        v = _min;
    }
    clampAndSet(v);
    return true;
}

bool GScrollBar::onMouseUp(int x, int y) {
    (void)x; (void)y;
    _thumbDragging = false;
    _pressedPart   = PartNone;
    invalidate();
    return true;
}

bool GScrollBar::onKeyDown(int key) {
    int lineStep = (_pageSize > 10) ? _pageSize / 10 : 1;
    if (_orientation == Vertical) {
        if (key == 0x26) { clampAndSet(_value - lineStep); return true; }
        if (key == 0x28) { clampAndSet(_value + lineStep); return true; }
        if (key == 0x24) { clampAndSet(_min);              return true; } //Home
        if (key == 0x23) { clampAndSet(_max);              return true; } //End
    } else {
        if (key == 0x25) { clampAndSet(_value - lineStep); return true; }
        if (key == 0x27) { clampAndSet(_value + lineStep); return true; }
        if (key == 0x24) { clampAndSet(_min);              return true; } //Home
        if (key == 0x23) { clampAndSet(_max);              return true; } //End
    }
    return false;
}

bool GScrollBar::onMouseWheel(int delta) {
    int lineStep = (_pageSize > 10) ? _pageSize / 10 : 1;
    clampAndSet(_value - delta * lineStep);
    return true;
}

void GScrollBar::onFocus() { invalidate(); }
void GScrollBar::onBlur()  { invalidate(); }
