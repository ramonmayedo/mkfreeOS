#include "iconfont.h"

GiconFont::GiconFont() : Gfont("a/system/fonts/Marlett.fnt") {}

GiconFont& GiconFont::instance() {
    static GiconFont* inst = new GiconFont();
    return *inst;
}
