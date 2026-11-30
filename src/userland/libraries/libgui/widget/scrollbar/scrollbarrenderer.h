#ifndef SCROLLBARRENDERER_H
#define SCROLLBARRENDERER_H
#include "../core/paintcontext.h"

class GScrollBar;

struct ScrollBarRenderer {
    static void paint(PaintContext& ctx, const GScrollBar& sb);
};

#endif
