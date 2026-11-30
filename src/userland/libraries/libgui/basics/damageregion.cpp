#include "damageregion.h"

DamageRegion::DamageRegion() : _count(0) {}

void DamageRegion::add(const Grect& r) {
    //Merge iterativo con cada existente que intersecte. Cuando se une, se
    //remueve el viejo (shift-down) y se re-checkea el mismo indice — la
    //union puede alcanzar mas rects ya presentes.
    Grect acc = r;
    for (int i = 0; i < _count; i++) {
        if (_rects[i].intersects(acc)) {
            acc |= _rects[i];
            for (int j = i; j < _count - 1; j++) _rects[j] = _rects[j + 1];
            _count--;
            i--;
        }
    }
    if (_count >= MAX_RECTS) {
        //No hay slot. Colapsar bbox(existentes ∪ acc) en un solo rect para
        //no perder daño silenciosamente. El caller (composer::pushDamage)
        //igual tiene su propio guard con collapseTo(screen), pero después
        //del merge _count puede quedar por debajo de MAX_RECTS y no dispararlo.
        Grect bbox = acc;
        for (int i = 0; i < _count; i++) bbox |= _rects[i];
        _count = 0;
        _rects[_count++] = bbox;
        return;
    }
    _rects[_count++] = acc;
}

void DamageRegion::collapseTo(const Grect& r) {
    _count = 0;
    _rects[_count++] = r;
}

bool  DamageRegion::empty() const     { return _count == 0; }
int   DamageRegion::count() const     { return _count; }
Grect DamageRegion::get(int i) const  {
    if (i < 0 || i >= _count) return Grect();
    return _rects[i];
}
void  DamageRegion::clear()           { _count = 0; }

void DamageRegion::swap(DamageRegion& other) {
    int n = _count > other._count ? _count : other._count;
    for (int i = 0; i < n; i++) {
        Grect t          = _rects[i];
        _rects[i]        = other._rects[i];
        other._rects[i]  = t;
    }
    int t        = _count;
    _count       = other._count;
    other._count = t;
}

Grect DamageRegion::boundingBox() const {
    if (_count == 0) return Grect();
    Grect bbox = _rects[0];
    for (int i = 1; i < _count; i++) bbox |= _rects[i];
    return bbox;
}

int DamageRegion::totalArea() const {
    int area = 0;
    for (int i = 0; i < _count; i++)
        area += _rects[i].width() * _rects[i].height();
    return area;
}
