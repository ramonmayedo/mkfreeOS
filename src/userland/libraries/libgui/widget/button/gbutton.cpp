#include "gbutton.h"
#include "buttonrenderer.h"
#include "../../basics/textlayout.h"

GButton::GButton(int x, int y, int w, int h, const char* text)
    : GControl(x, y, w, h),
      _text(text ? text : ""),
      _font(nullptr) {}

void GButton::setText(const char* t) {
    _text = t ? t : "";
    invalidate();
}

void GButton::setFont(Gfont* f) {
    _font = f;
    invalidate();
}

Gsize GButton::preferredSize() const {
    if (!_font) return _bounds.size();
    Gsize ts = TextLayout::textSize(_font, const_cast<string&>(_text).c_str());
    return Gsize(ts.width() + 8 * 2, ts.height() + 4 * 2);
}

void GButton::onPaint(PaintContext& ctx) {
    ctx.widgetState = computeState();
    ButtonRenderer::paint(ctx, *this);
}

bool GButton::onMouseDown(int x, int y) {
    (void)x; (void)y;
    requestFocus();
    invalidate();
    return true;
}

bool GButton::onMouseUp(int x, int y) {
    (void)x; (void)y;
    invalidate();
    return true;
}

bool GButton::onKeyDown(int key) {
    if (!enabled()) return false;
    if (key == ' ' || key == '\r' || key == '\n') {
        if (clicked) clicked(this);
        return true;
    }
    return false;
}

void GButton::onFocus() {
    invalidate();
}

void GButton::onBlur() {
    invalidate();
}
