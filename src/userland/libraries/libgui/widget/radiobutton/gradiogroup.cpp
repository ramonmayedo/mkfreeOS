#include "gradiogroup.h"
#include "gradiobutton.h"

void GRadioGroup::add(GRadioButton* btn) {
    _buttons.add(btn);
}

void GRadioGroup::remove(GRadioButton* btn) {
    for (int i = 0; i < _buttons.count(); i++) {
        if (_buttons.getItem(i) == btn) {
            _buttons.delet(i);
            return;
        }
    }
}

void GRadioGroup::select(GRadioButton* btn) {
    for (int i = 0; i < _buttons.count(); i++) {
        GRadioButton* b = _buttons.getItem(i);
        bool nowChecked = (b == btn);
        if (b->checked() != nowChecked) {
            b->setCheckedDirect(nowChecked);
            if (b->toggled) b->toggled(b);
        }
    }
}
