#include "scrollbarrenderer.h"
#include "gscrollbar.h"
#include "../../basics/canvasPainter.h"
#include "../../basics/iconfont.h"
#include "../core/theme.h"

void ScrollBarRenderer::paint(PaintContext& ctx, const GScrollBar& sb) {
    if (!ctx.canvas || !ctx.theme) return;
    const ScrollBarStyle& s = ctx.theme->scrollbar;
    bool disabled = ctx.widgetState & wstDisabled;
    bool hover    = ctx.widgetState & wstHover;
    bool vert     = (sb.orientation() == GScrollBar::Vertical);

    //track completo con borde
    ctx.canvas->drawRectBorder(ctx.widgetRect, s.track, ctx.theme->borderNormal);

    int t = s.thickness;
    Grect startBtn = vert ? Grect(0, 0, ctx.widgetRect.width(), t)
                          : Grect(0, 0, t, ctx.widgetRect.height());
    Grect endBtn   = vert ? Grect(0, ctx.widgetRect.height() - t, ctx.widgetRect.width(), t)
                          : Grect(ctx.widgetRect.width() - t, 0, t, ctx.widgetRect.height());

    //botones: estado de press independiente por parte
    Gcolor startBg = (sb.pressedPart() == GScrollBar::PartStartButton)
                   ? s.thumbPressed : s.track;
    Gcolor endBg   = (sb.pressedPart() == GScrollBar::PartEndButton)
                   ? s.thumbPressed : s.track;
    ctx.canvas->drawRectBorder(startBtn, startBg, ctx.theme->borderNormal);
    ctx.canvas->drawRectBorder(endBtn,   endBg,   ctx.theme->borderNormal);

    {
        Gcolor arrowColor = disabled ? ctx.theme->textDisabled : ctx.theme->textPrimary;
        char startGlyph = vert ? GiconFont::glyph(icArrowUp)   : GiconFont::glyph(icArrowLeft);
        char endGlyph   = vert ? GiconFont::glyph(icArrowDown) : GiconFont::glyph(icArrowRight);
        int fw = sb.arrowFont()->width;
        int fh = sb.arrowFont()->height;
        int sX = startBtn.x() + (startBtn.width()  - fw) / 2;
        int sY = startBtn.y() + (startBtn.height() - fh) / 2;
        ctx.canvas->drawGlyp(Grect(sX, sY, fw, fh), 0, sb.arrowFont(), startGlyph, arrowColor);
        int eX = endBtn.x() + (endBtn.width()  - fw) / 2;
        int eY = endBtn.y() + (endBtn.height() - fh) / 2;
        ctx.canvas->drawGlyp(Grect(eX, eY, fw, fh), 0, sb.arrowFont(), endGlyph, arrowColor);
    }

    //thumb con borde, estado de press independiente
    Grect tr = sb.thumbRect();
    if (!tr.isEmpty()) {
        bool thumbPressed = (sb.pressedPart() == GScrollBar::PartThumb);
        Gcolor thumbColor = disabled     ? s.thumbDisabled
                          : thumbPressed ? s.thumbPressed
                          : hover        ? s.thumbHover
                          :                s.thumb;
        ctx.canvas->drawRectBorder(tr, thumbColor, ctx.theme->borderNormal);
    }

    if (ctx.widgetState & wstFocused)
        ctx.canvas->borderColor(1, ctx.widgetRect, ctx.theme->focusOutline);
}
