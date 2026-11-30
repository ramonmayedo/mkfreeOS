#include "labelrenderer.h"
#include "glabel.h"
#include "../../basics/canvasPainter.h"
#include "../../basics/textlayout.h"
#include "../core/theme.h"

void LabelRenderer::paint(PaintContext& ctx, const GLabel& label) {
    if (!ctx.canvas || !ctx.theme) return;
    if (!label.font()) return;
    Gcolor color = (ctx.widgetState & wstDisabled)
                 ? ctx.theme->label.textDisabled
                 : ctx.theme->label.text;
    TextLayout::draw(ctx.canvas, ctx.widgetRect, ctx.theme->label.textMargin,
                     label.font(), label.text(), color,
                     label.alignment(), label.wordWrap());
}
