#ifndef BUTTONRENDERER_H
#define BUTTONRENDERER_H
#include "../core/paintcontext.h"

class GButton;

class ButtonRenderer {
public:
    static void paint(PaintContext& ctx, const GButton& btn);
};

#endif
