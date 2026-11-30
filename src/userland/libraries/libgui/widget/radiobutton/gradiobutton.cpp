#include "gradiobutton.h"
#include "radiobuttonrenderer.h"
#include "../core/theme.h"

GRadioButton::GRadioButton(int x, int y, int w, int h, const char* text)
    : GControl(x, y, w, h),
      _text(text ? text : ""),
      _font(nullptr),
      _checked(false),
      _group(nullptr),
      _textAlign(talignCenterTop) {}

void GRadioButton::setText(const char* t) {
    _text = t ? t : "";
    invalidate();
}

void GRadioButton::setFont(Gfont* f) {
    _font = f;
    invalidate();
}

void GRadioButton::setTextAlignment(int align) {
    _textAlign = align;
    invalidate();
}

void GRadioButton::setGroup(GRadioGroup* g) {
    if (_group == g) return;
    if (_group) _group->remove(this);
    _group = g;
    if (_group) _group->add(this);
}

void GRadioButton::setChecked(bool c) {
    if (c && _group) { _group->select(this); return; }
    setCheckedDirect(c);
    if (toggled) toggled(this);
}

void GRadioButton::setCheckedDirect(bool c) {
    if (_checked == c) return;
    _checked = c;
    invalidate();
}

void GRadioButton::select() {
    if (_group) _group->select(this);
    else        { setCheckedDirect(true); if (toggled) toggled(this); }
}

Gsize GRadioButton::preferredSize() const {
    const CheckStyle& s = Theme::defaultTheme().radio;
    int boxSize = s.boxSize;
    int spacing = s.spacing;
    int padding = s.textMargin;
    if (!_font) return Gsize(boxSize + padding * 2, boxSize + padding * 2);
    int len   = const_cast<string&>(_text).Lenght();
    if (len == 0) len = 1;
    int charW = _font->width + _font->spaceSeparator;
    int w     = boxSize + spacing + len * charW + padding * 2;
    int h     = (boxSize > _font->height ? boxSize : _font->height) + padding * 2;
    return Gsize(w, h);
}

void GRadioButton::onPaint(PaintContext& ctx) {
    ctx.widgetState = computeState();
    RadioButtonRenderer::paint(ctx, *this);
}

bool GRadioButton::onMouseDown(int x, int y) {
    (void)x; (void)y;
    requestFocus();
    invalidate();
    return true;
}

bool GRadioButton::onMouseUp(int x, int y) {
    bool inside = (x >= 0 && x < _bounds.width() &&
                   y >= 0 && y < _bounds.height());
    if (inside) select();
    invalidate();
    return true;
}

bool GRadioButton::onKeyDown(int key) {
    if (!enabled()) return false;
    if (key == ' ') { select(); return true; }
    return false;
}

void GRadioButton::onFocus() { invalidate(); }
void GRadioButton::onBlur () { invalidate(); }
