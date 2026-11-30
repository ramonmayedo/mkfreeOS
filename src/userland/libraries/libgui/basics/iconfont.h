#ifndef ICONFONT_H
#define ICONFONT_H
#include "font.h"

enum GuiIcon {
    icArrowUp = 0,
    icArrowDown,
    icArrowLeft,
    icArrowRight,
    icClose,
    icMinimize,
    icMaximize
};

class GiconFont : public Gfont {
public:
    static GiconFont& instance();
    static char glyph(GuiIcon ic) {
        switch (ic) {
            case icArrowUp:    return '5';
            case icArrowDown:  return '6';
            case icArrowLeft:  return '3';
            case icArrowRight: return '4';
            case icClose:      return 'r';
            case icMinimize:   return '0';
            case icMaximize:   return '1';
            default:           return '5';
        }
    }
private:
    GiconFont();
};

#endif
