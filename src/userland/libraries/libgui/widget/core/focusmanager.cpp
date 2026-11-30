#include "focusmanager.h"
#include "iwidget.h"

FocusManager::FocusManager() : _focused(0) {}

bool FocusManager::setFocus(IWidget* w) {
    //w == 0 (clear focus) siempre permitido. w != 0 debe aceptar teclado.
    if (w && !w->canFocus()) return false;
    if (_focused == w) return false;
    IWidget* old = _focused;
    _focused = w;
    if (old)      old->onBlur();
    if (_focused) _focused->onFocus();
    return true;
}
