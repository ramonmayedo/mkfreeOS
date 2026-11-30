#include "glabel.h"
#include "labelrenderer.h"
#include "../../basics/textlayout.h"
#include "../core/theme.h"

GLabel::GLabel(int x, int y, int w, int h,
               const char* text, Gfont* font)
    : GWidget(x, y, w, h),
      _text(text ? text : ""),
      _font(font),
      _align(talignCenter),
      _wordWrap(false) {}

void GLabel::setText(const char* t) {
    _text = t ? t : "";
    invalidate();
}

void GLabel::setFont(Gfont* f) {
    _font = f;
    invalidate();
}

void GLabel::setWordWrap(bool w) {
    _wordWrap = w;
    invalidate();
}

void GLabel::setAlignment(int align) {
    _align = align;
    invalidate();
}

Gsize GLabel::preferredSize() const {
    if (!_font) return _bounds.size();
    int padding = Theme::defaultTheme().label.textMargin;
    return TextLayout::measure(_font, const_cast<string&>(_text).c_str(),
                               _bounds.width(), _wordWrap, padding);
}

void GLabel::onPaint(PaintContext& ctx) {
    ctx.widgetState = enabled() ? wstNone : wstDisabled;
    LabelRenderer::paint(ctx, *this);
}
