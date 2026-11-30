#include "gpoint.h"

Gpoint Gpoint::translate(int dx, int dy) const {
    return Gpoint(px + dx, py + dy);
}

Gpoint Gpoint::translate(const Gpoint& p) const {
    return Gpoint(px + p.px, py + p.py);
}

bool Gpoint::operator==(const Gpoint& p) const {
    return px == p.px && py == p.py;
}

Gpoint Gpoint::operator-() const {
    return Gpoint(-px, -py);
}

Gpoint Gpoint::operator-(const Gpoint& p) const {
    return Gpoint(px - p.px, py - p.py);
}

Gpoint Gpoint::operator+(const Gpoint& p) const {
    return Gpoint(px + p.px, py + p.py);
}

Gpoint& Gpoint::operator+=(const Gpoint& p) {
    px += p.px;
    py += p.py;
    return *this;
}

Gpoint& Gpoint::operator-=(const Gpoint& p) {
    px -= p.px;
    py -= p.py;
    return *this;
}
