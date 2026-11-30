#ifndef LABELRENDERER_H
#define LABELRENDERER_H
#include "../core/paintcontext.h"

class GLabel;

class LabelRenderer {
public:
    static void paint(PaintContext& ctx, const GLabel& label);
};

#endif
