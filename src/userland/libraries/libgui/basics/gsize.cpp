#include "gsize.h"

bool Gsize::operator==(const Gsize& s) const {
    return swidth == s.swidth && sheight == s.sheight;
}

Gsize Gsize::operator-(const Gsize& s) const {
    return Gsize(swidth - s.swidth, sheight - s.sheight);
}

Gsize Gsize::operator+(const Gsize& s) const {
    return Gsize(swidth + s.swidth, sheight + s.sheight);
}

Gsize& Gsize::operator+=(const Gsize& s) {
    swidth  += s.swidth;
    sheight += s.sheight;
    return *this;
}

Gsize& Gsize::operator-=(const Gsize& s) {
    swidth  -= s.swidth;
    sheight -= s.sheight;
    return *this;
}
