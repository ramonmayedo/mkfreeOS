#ifndef GLINEEDIT_H
#define GLINEEDIT_H
#include "gtexteditor.h"

//Editor de una sola linea. Toda la logica de edicion vive en GTextEditor —
//aqui solo dos override: filtrar '\n' y disparar callback en Enter.
//Uso tipico:
//   GLineEdit* input = new GLineEdit(x, y, w, h);
//   input->setFont(myFont);
//   input->setPlaceholder("nombre de archivo");
//   input->onEnter = [](GLineEdit* le) { open(le->text()); };
class GLineEdit : public GTextEditor {
public:
    GLineEdit(int x, int y, int w, int h);

    typedef void (EnterCallback)(GLineEdit* sender);
    EnterCallback* onEnter = 0;

protected:
    bool acceptsChar(unsigned int cp) override;
    bool onEnterKey() override;
};

#endif
