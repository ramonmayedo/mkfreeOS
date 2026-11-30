#include "checkboxrenderer.h"
#include "gcheckbox.h"
#include "../../basics/canvasPainter.h"
#include "../core/theme.h"

void CheckboxRenderer::paint(PaintContext& ctx, const GCheckBox& cb) {
    if (!ctx.canvas || !ctx.theme) return;
    const CheckStyle& s = ctx.theme->checkbox;
    bool disabled = ctx.widgetState & wstDisabled;
    bool hover    = ctx.widgetState & wstHover;

    Gcolor bg  = disabled ? s.backgroundDisabled
               : hover    ? s.backgroundHover
               :            s.background;
    Gcolor fg  = disabled ? s.textDisabled  : s.text;
    Gcolor ind = disabled ? s.indicatorDisabled : s.indicator;

    //cuadro centrado verticalmente
    int boxY = ctx.widgetRect.y() + (ctx.widgetRect.height() - s.boxSize) / 2;
    Grect box(ctx.widgetRect.x(), boxY, s.boxSize, s.boxSize);
    ctx.canvas->drawRectBorder(box, bg, ctx.theme->borderNormal);

    //indicador proporcional al boxSize, centrado en el cuadro
    if (cb.state() != csUnchecked) {
        int indSize = s.boxSize / 2;
        int m = (s.boxSize - indSize) / 2;
        Grect inner(box.x() + m, box.y() + m, indSize, indSize);
        if (cb.state() == csIndeterminate) {
            //indeterminate: cuadrado con borde, sin relleno
            ctx.canvas->drawRectBorder(inner, ctx.theme->borderNormal, ind);
        } else {
            ctx.canvas->drawRect(inner, ind);
        }
    }

    //texto a la derecha del cuadro
    if (cb.font()) {
        Grect tr(ctx.widgetRect.x() + s.boxSize + s.spacing,
                 ctx.widgetRect.y(),
                 ctx.widgetRect.width() - s.boxSize - s.spacing,
                 ctx.widgetRect.height());
        ctx.canvas->drawText(tr, s.textMargin, cb.font(),
                             string(cb.text()), fg, cb.textAlignment());
    }

    if (ctx.widgetState & wstFocused)
        ctx.canvas->borderColor(1, ctx.widgetRect, ctx.theme->focusOutline);
}
