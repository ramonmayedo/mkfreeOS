#include "gcolor.h"

Gcolor::Gcolor(unsigned char r, unsigned char g, unsigned char b)
    : vcolor(0xFF000000u | ((unsigned)r << 16) | ((unsigned)g << 8) | (unsigned)b) {}

Gcolor::Gcolor(unsigned char r, unsigned char g, unsigned char b, unsigned char a)
    : vcolor(((unsigned)a << 24) | ((unsigned)r << 16) | ((unsigned)g << 8) | (unsigned)b) {}

void Gcolor::setred(unsigned char r) {
    vcolor = (vcolor & 0xFF00FFFF) | ((unsigned)r << 16);
}

void Gcolor::setgreen(unsigned char g) {
    vcolor = (vcolor & 0xFFFF00FF) | ((unsigned)g << 8);
}

void Gcolor::setblue(unsigned char b) {
    vcolor = (vcolor & 0xFFFFFF00) | (unsigned)b;
}

void Gcolor::setalpha(unsigned char a) {
    vcolor = (vcolor & 0x00FFFFFF) | ((unsigned)a << 24);
}

Gcolor Gcolor::withAlpha(unsigned char a) const {
    return Gcolor((int)((vcolor & 0x00FFFFFF) | ((unsigned)a << 24)));
}

Gcolor Gcolor::grayScale() const {
    unsigned char g = (unsigned char)((red() + green() + blue()) / 3);
    return Gcolor(g, g, g);
}

Gcolor Gcolor::darken() const {
    return Gcolor((unsigned char)(red() / 2),
                  (unsigned char)(green() / 2),
                  (unsigned char)(blue() / 2));
}

Gcolor Gcolor::lighten() const {
    return Gcolor((unsigned char)((red()   + 255) / 2),
                  (unsigned char)((green() + 255) / 2),
                  (unsigned char)((blue()  + 255) / 2));
}

Gcolor Gcolor::inverted() const {
    return Gcolor((unsigned char)~red(),
                  (unsigned char)~green(),
                  (unsigned char)~blue());
}
