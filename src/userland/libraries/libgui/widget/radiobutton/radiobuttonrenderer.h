#ifndef RADIOBUTTONRENDERER_H
#define RADIOBUTTONRENDERER_H
#include "../core/paintcontext.h"

class GRadioButton;

class RadioButtonRenderer {
public:
    static void paint(PaintContext& ctx, const GRadioButton& rb);
};

#endif
