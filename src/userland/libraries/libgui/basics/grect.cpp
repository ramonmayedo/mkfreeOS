#include "grect.h"
#include "templates.h"

Gpoint Grect::center() const {
    return Gpoint(_origin.x() + _size.width()  / 2,
                  _origin.y() + _size.height() / 2);
}

bool Grect::contains(int cx, int cy) const {
    return cx >= left() && cx <= right() && cy >= top() && cy <= bottom();
}

bool Grect::contains(const Gpoint& p) const {
    return contains(p.x(), p.y());
}

bool Grect::contains(const Gpoint& p, const Gsize& s) const {
    return p.x() >= left() && (p.x() + s.width()  - 1) <= right()
        && p.y() >= top()  && (p.y() + s.height() - 1) <= bottom();
}

bool Grect::contains(const Grect& r) const {
    return left() <= r.left() && right() >= r.right()
        && top()  <= r.top()  && bottom() >= r.bottom();
}

bool Grect::intersects(const Grect& r) const {
    return left() <= r.right() && r.left() <= right()
        && top()  <= r.bottom() && r.top()  <= bottom();
}

Grect Grect::intersected(const Grect& a, const Grect& b) const {
    int newLeft   = max(a.left(),   b.left());
    int newRight  = min(a.right(),  b.right());
    int newTop    = max(a.top(),    b.top());
    int newBottom = min(a.bottom(), b.bottom());
    if (newLeft > newRight || newTop > newBottom) return Grect();
    return Grect(newLeft, newTop, newRight - newLeft + 1, newBottom - newTop + 1);
}

int Grect::subtract(const Grect& r, Grect* out) const {
    if (!intersects(r)) return 0;
    int n = 0;
    if (left() > r.left()) {
        out[n++] = Grect(r.left(), r.top(), left() - r.left(), r.height());
    }
    if (top() > r.top()) {
        out[n++] = Grect(left(), r.top(), width(), top() - r.top());
    }
    if (r.right() > right()) {
        out[n++] = Grect(right() + 1, r.top(), r.right() - right(), r.height());
    }
    if (r.bottom() > bottom()) {
        out[n++] = Grect(left(), bottom() + 1, width(), r.bottom() - bottom());
    }
    return n;
}

Grect Grect::operator&(const Grect& r) const {
    return intersected(*this, r);
}

Grect& Grect::operator&=(const Grect& r) {
    *this = intersected(*this, r);
    return *this;
}

Grect Grect::operator|(const Grect& r) const {
    if (isEmpty())   return r;
    if (r.isEmpty()) return *this;
    int minLeft   = min(left(),   r.left());
    int maxRight  = max(right(),  r.right());
    int minTop    = min(top(),    r.top());
    int maxBottom = max(bottom(), r.bottom());
    return Grect(minLeft, minTop,
                 maxRight  - minLeft + 1,
                 maxBottom - minTop  + 1);
}

Grect& Grect::operator|=(const Grect& r) {
    *this = *this | r;
    return *this;
}

bool Grect::operator==(const Grect& r) const {
    return _origin == r._origin && _size == r._size;
}

void Grect::shrink(int dw, int dh) {
    _origin.setxy(_origin.x() + dw / 2, _origin.y() + dh / 2);
    _size = Gsize(_size.width() - dw, _size.height() - dh);
}

void Grect::shrink(const Gpoint& p) {
    shrink(p.x(), p.y());
}

void Grect::expand(int dw, int dh) {
    _size = Gsize(_size.width() + dw, _size.height() + dh);
}

void Grect::alignLeft(const Grect& r) {
    _origin.setx(r.left());
}

void Grect::alignRight(const Grect& r) {
    _origin.setx(r.left() + r.width() - _size.width());
}

void Grect::alignTop(const Grect& r) {
    _origin.sety(r.top());
}

void Grect::alignBottom(const Grect& r) {
    _origin.sety(r.top() + r.height() - _size.height());
}

void Grect::alignCenterHorizontal(const Grect& r) {
    _origin.setx(r.center().x() - _size.width() / 2);
}

void Grect::alignCenterVertical(const Grect& r) {
    _origin.sety(r.center().y() - _size.height() / 2);
}

void Grect::alignCenter(const Grect& r) {
    alignCenterHorizontal(r);
    alignCenterVertical(r);
}
