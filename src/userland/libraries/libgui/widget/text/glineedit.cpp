#include "glineedit.h"

GLineEdit::GLineEdit(int x, int y, int w, int h)
    : GTextEditor(x, y, w, h) {}

bool GLineEdit::acceptsChar(unsigned int cp) {
    //Rechaza newlines — un GLineEdit siempre es single-line.
    if (cp == '\n' || cp == '\r') return false;
    return GTextEditor::acceptsChar(cp);
}

bool GLineEdit::onEnterKey() {
    //Enter dispara el callback si esta seteado. Retornamos true en cualquier
    //caso — el motor base no debe caer al fallback de insertar '\n'.
    if (onEnter) onEnter(this);
    return true;
}
