#ifndef gpointH
#define gpointH

class Gpoint {
public:
    Gpoint()                     : px(0), py(0) {}
    Gpoint(int x, int y)         : px(x), py(y) {}

    int  x() const               { return px; }
    int  y() const               { return py; }
    void setx(int x)             { px = x; }
    void sety(int y)             { py = y; }
    void setxy(int x, int y)     { px = x; py = y; }
    void move(int dx, int dy)    { px += dx; py += dy; }
    void move(const Gpoint& d)   { px += d.px; py += d.py; }

    Gpoint translate(int dx, int dy) const;
    Gpoint translate(const Gpoint& p) const;

    bool    operator==(const Gpoint& p) const;
    Gpoint  operator-() const;
    Gpoint  operator-(const Gpoint& p) const;
    Gpoint  operator+(const Gpoint& p) const;
    Gpoint& operator+=(const Gpoint& p);
    Gpoint& operator-=(const Gpoint& p);

private:
    int px, py;
};

#endif
