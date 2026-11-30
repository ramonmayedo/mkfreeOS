#ifndef GRADIOGROUP_H
#define GRADIOGROUP_H
#include "../../basics/list.h"

class GRadioButton;

class GRadioGroup {
public:
    void add   (GRadioButton* btn);
    void remove(GRadioButton* btn);
    void select(GRadioButton* btn);
private:
    Clist<GRadioButton*> _buttons;
};

#endif
