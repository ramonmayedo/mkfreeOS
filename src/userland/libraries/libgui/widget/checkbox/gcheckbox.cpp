#include "gcheckbox.h"
#include "checkboxrenderer.h"
#include "../core/theme.h"

GCheckBox::GCheckBox(int x, int y, int w, int h, const char* text)
    : GControl(x, y, w, h),
      _text(text ? text : ""),
      _font(nullptr),
      _state(csUnchecked),
      _textAlign(talignCenterTop) {}

void GCheckBox::setText(const char* t) {
    _text = t ? t : "";
    invalidate();
}

void GCheckBox::setFont(Gfont* f) {
    _font = f;
    invalidate();
}

void GCheckBox::setState(CheckState s) {
    if (_state == s) return;
    _state = s;
    invalidate();
}

void GCheckBox::setTextAlignment(int align) {
    _textAlign = align;
    invalidate();
}

void GCheckBox::toggle() {
    //Interaccion de usuario: indeterminate y unchecked van a checked; checked -> unchecked
    CheckState next = (_state == csChecked) ? csUnchecked : csChecked;
    setState(next);
    if (toggled) toggled(this);
}

Gsize GCheckBox::preferredSize() const {
    const CheckStyle& s = Theme::defaultTheme().checkbox;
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

void GCheckBox::onPaint(PaintContext& ctx) {
    ctx.widgetState = computeState();
    CheckboxRenderer::paint(ctx, *this);
}

bool GCheckBox::onMouseDown(int x, int y) {
    (void)x; (void)y;
    requestFocus();
    invalidate();   //_pressed ya fue seteado por dispatchMouse, muestra estado pressed
    return true;
}

bool GCheckBox::onMouseUp(int x, int y) {
    //Toggle solo si el Up cae dentro del widget — click cancelable arrastrando fuera
    bool inside = (x >= 0 && x < _bounds.width() &&
                   y >= 0 && y < _bounds.height());
    if (inside) toggle();
    invalidate();
    return true;
}

bool GCheckBox::onKeyDown(int key) {
    if (!enabled()) return false;
    if (key == ' ') { toggle(); return true; }
    return false;
}

void GCheckBox::onFocus() { invalidate(); }
void GCheckBox::onBlur () { invalidate(); }
