#ifndef CHECKBOXRENDERER_H
#define CHECKBOXRENDERER_H
#include "../core/paintcontext.h"

class GCheckBox;

class CheckboxRenderer {
public:
    static void paint(PaintContext& ctx, const GCheckBox& cb);
};

#endif
