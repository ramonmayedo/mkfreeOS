#ifndef gcolorH
#define gcolorH

class Gcolor {
public:
    Gcolor()                                                   : vcolor(0) {}
    Gcolor(int color)                                          : vcolor(color) {}
    Gcolor(unsigned char r, unsigned char g, unsigned char b);
    Gcolor(unsigned char r, unsigned char g, unsigned char b, unsigned char a);

    void setcolor(int color)          { vcolor = color; }
    int  valColor() const             { return vcolor; }

    unsigned char red()   const       { return (vcolor >> 16) & 0xFF; }
    unsigned char green() const       { return (vcolor >>  8) & 0xFF; }
    unsigned char blue()  const       { return  vcolor        & 0xFF; }
    unsigned char alpha() const       { return (vcolor >> 24) & 0xFF; }

    void setred  (unsigned char r);
    void setgreen(unsigned char g);
    void setblue (unsigned char b);
    void setalpha(unsigned char a);

    Gcolor withAlpha(unsigned char a) const;
    Gcolor grayScale() const;
    Gcolor darken()    const;
    Gcolor lighten()   const;
    Gcolor inverted()  const;

    bool operator==(const Gcolor& c) const { return vcolor == c.vcolor; }
    bool operator!=(const Gcolor& c) const { return vcolor != c.vcolor; }

private:
    int vcolor;
};

#endif
