#include "buttonrenderer.h"
#include "gbutton.h"
#include "../../basics/canvasPainter.h"
#include "../core/theme.h"

void ButtonRenderer::paint(PaintContext& ctx, const GButton& btn) {
    if (!ctx.canvas || !ctx.theme) return;
    const ButtonStyle& s = ctx.theme->button;

    Gcolor bg;
    if      (ctx.widgetState & wstDisabled) bg = s.backgroundDisabled;
    else if (ctx.widgetState & wstPressed)  bg = s.backgroundPressed;
    else if (ctx.widgetState & wstHover)    bg = s.backgroundHover;
    else                                    bg = s.background;

    Gcolor fg = (ctx.widgetState & wstDisabled) ? s.textDisabled : s.text;

    ctx.canvas->drawRectBorder(ctx.widgetRect, bg, ctx.theme->borderNormal);

    if (btn.font()) {
        ctx.canvas->drawText(ctx.widgetRect, s.textMargin, btn.font(),
                             string(btn.text()), fg, talignCenter);
    }

    //Outline de foco independiente del background
    if (ctx.widgetState & wstFocused) {
        ctx.canvas->borderColor(1, ctx.widgetRect, ctx.theme->focusOutline);
    }
}
