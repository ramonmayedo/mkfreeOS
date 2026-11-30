#ifndef grectH
#define grectH
#include "gpoint.h"
#include "gsize.h"

class Grect {
public:
    Grect() = default;
    Grect(int x, int y, int width, int height) : _origin(x, y), _size(width, height) {}
    Grect(const Gpoint& origin, const Gsize& size) : _origin(origin), _size(size) {}
    Grect(const Grect& rect) = default;
    Grect& operator=(const Grect& rect) = default;

    // Acceso a los componentes
    const Gpoint& origin() const   { return _origin; }
    const Gsize&  size()   const   { return _size; }

    // Forwarders — preservan la API antigua heredada de Gpoint/Gsize
    int  x() const                 { return _origin.x(); }
    int  y() const                 { return _origin.y(); }
    int  width() const             { return _size.width(); }
    int  height() const            { return _size.height(); }
    void setx(int v)               { _origin.setx(v); }
    void sety(int v)               { _origin.sety(v); }
    void setxy(int x, int y)       { _origin.setxy(x, y); }
    void setwidth(int v)           { _size.setwidth(v); }
    void setheight(int v)          { _size.setheight(v); }
    void move(int dx, int dy)      { _origin.move(dx, dy); }
    void move(const Gpoint& d)     { _origin.move(d); }
    void move(const Grect& r)      { _origin.move(r.origin()); }

    Gpoint translate(int dx, int dy) const     { return _origin.translate(dx, dy); }
    Gpoint translate(const Gpoint& p) const    { return _origin.translate(p); }

    // Bordes
    int  left() const              { return _origin.x(); }
    int  top() const               { return _origin.y(); }
    int  right() const             { return _origin.x() + _size.width()  - 1; }
    int  bottom() const            { return _origin.y() + _size.height() - 1; }
    void setright(int r)           { _size.setwidth(r  - _origin.x() + 1); }
    void setbottom(int b)          { _size.setheight(b - _origin.y() + 1); }
    Gpoint center() const;
    bool   isEmpty() const         { return _size.isEmpty(); }

    // Contención
    bool contains(int x, int y) const;
    bool contains(const Gpoint& p) const;
    bool contains(const Gpoint& p, const Gsize& s) const;
    bool contains(const Grect& r) const;

    // Intersección / unión / resta
    bool  intersects(const Grect& r) const;
    Grect intersected(const Grect& a, const Grect& b) const;
    int   subtract(const Grect& r, Grect* out) const;

    Grect  operator&(const Grect& r) const;
    Grect& operator&=(const Grect& r);
    Grect  operator|(const Grect& r) const;
    Grect& operator|=(const Grect& r);
    bool   operator==(const Grect& r) const;

    // Ajustes
    void shrink(int dw, int dh);
    void shrink(const Gpoint& p);
    void expand(int dw, int dh);

    // Alineación
    void alignLeft(const Grect& r);
    void alignRight(const Grect& r);
    void alignTop(const Grect& r);
    void alignBottom(const Grect& r);
    void alignCenterHorizontal(const Grect& r);
    void alignCenterVertical(const Grect& r);
    void alignCenter(const Grect& r);

private:
    Gpoint _origin;
    Gsize  _size;
};

#endif
