#include "gcontrol.h"

GControl::GControl(int x, int y, int w, int h)
    : GWidget(x, y, w, h), _hovered(false) {}

void GControl::onMouseEnter() {
    _hovered = true;
    invalidate();
}

void GControl::onMouseLeave() {
    _hovered = false;
    invalidate();
}

int GControl::computeState() const {
    int state = wstNone;
    if (!enabled())  state |= wstDisabled;
    if (_hovered)    state |= wstHover;
    if (_pressed)    state |= wstPressed;
    if (hasFocus())  state |= wstFocused;
    return state;
}
