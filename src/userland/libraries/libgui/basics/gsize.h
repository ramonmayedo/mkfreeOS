#ifndef gsizeH
#define gsizeH

class Gsize {
public:
    Gsize()                          : swidth(0), sheight(0) {}
    Gsize(int width, int height)     : swidth(width), sheight(height) {}

    int  width() const               { return swidth; }
    int  height() const              { return sheight; }
    void setwidth(int width)         { swidth = width; }
    void setheight(int height)       { sheight = height; }
    bool isEmpty() const             { return swidth == 0 || sheight == 0; }

    bool   operator==(const Gsize& s) const;
    Gsize  operator-(const Gsize& s) const;
    Gsize  operator+(const Gsize& s) const;
    Gsize& operator+=(const Gsize& s);
    Gsize& operator-=(const Gsize& s);

private:
    int swidth, sheight;
};

#endif
