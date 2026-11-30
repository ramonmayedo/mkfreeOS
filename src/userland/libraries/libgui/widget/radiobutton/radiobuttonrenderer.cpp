#include "radiobuttonrenderer.h"
#include "gradiobutton.h"
#include "../../basics/canvasPainter.h"
#include "../core/theme.h"

void RadioButtonRenderer::paint(PaintContext& ctx, const GRadioButton& rb) {
    if (!ctx.canvas || !ctx.theme) return;
    const CheckStyle& s = ctx.theme->radio;
    bool disabled = ctx.widgetState & wstDisabled;
    bool hover    = ctx.widgetState & wstHover;

    Gcolor bg  = disabled ? s.backgroundDisabled
               : hover    ? s.backgroundHover
               :            s.background;
    Gcolor fg  = disabled ? s.textDisabled  : s.text;
    Gcolor ind = disabled ? s.indicatorDisabled : s.indicator;

    //círculo centrado verticalmente
    int boxY = ctx.widgetRect.y() + (ctx.widgetRect.height() - s.boxSize) / 2;
    Grect box(ctx.widgetRect.x(), boxY, s.boxSize, s.boxSize);
    ctx.canvas->drawCircleBorder(box, bg, ctx.theme->borderNormal);

    //indicador proporcional al boxSize, centrado en el círculo
    if (rb.checked()) {
        int indSize = s.boxSize / 2;
        int m = (s.boxSize - indSize) / 2;
        Grect inner(box.x() + m, box.y() + m, indSize, indSize);
        ctx.canvas->drawCircle(inner, ind);
    }

    //texto a la derecha del círculo
    if (rb.font()) {
        Grect tr(ctx.widgetRect.x() + s.boxSize + s.spacing,
                 ctx.widgetRect.y(),
                 ctx.widgetRect.width() - s.boxSize - s.spacing,
                 ctx.widgetRect.height());
        ctx.canvas->drawText(tr, s.textMargin, rb.font(),
                             string(rb.text()), fg, rb.textAlignment());
    }

    if (ctx.widgetState & wstFocused)
        ctx.canvas->borderColor(1, ctx.widgetRect, ctx.theme->focusOutline);
}
