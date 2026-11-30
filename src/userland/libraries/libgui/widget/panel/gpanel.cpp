#include "gpanel.h"
#include "../core/theme.h"
#include "../core/paintcontext.h"
#include "../core/ilayoutmanager.h"
#include "../../basics/canvasPainter.h"

GPanel::GPanel(int x, int y, int w, int h)
    : GWidget(x, y, w, h) {
    const PanelStyle& s = Theme::defaultTheme().panel;
    _borderVisible = (s.borderWidth > 0);
    _padding       = s.padding;
    recomputeClientRect();
}

void GPanel::recomputeClientRect() {
    _clientRect = Grect(_padding, _padding,
                        _bounds.width()  - 2 * _padding,
                        _bounds.height() - 2 * _padding);
}

void GPanel::setBorderVisible(bool v) {
    if (_borderVisible == v) return;
    _borderVisible = v;
    invalidate();
}

void GPanel::setPadding(int p) {
    if (_padding == p) return;
    _padding = p;
    recomputeClientRect();
    doLayout();
    invalidate();
}

Gsize GPanel::preferredSize() const {
    if (!_layout) return _bounds.size();
    Gsize inner = _layout->preferredSize(this);
    return Gsize(inner.width()  + 2 * _padding,
                 inner.height() + 2 * _padding);
}

void GPanel::onPaint(PaintContext& ctx) {
    const PanelStyle& s = ctx.theme->panel;
    ctx.canvas->drawRect(ctx.widgetRect, s.background);
    if (_borderVisible)
        ctx.canvas->borderColor(s.borderWidth, ctx.widgetRect, s.border);
}
