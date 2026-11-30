#ifndef GCHECKBOX_H
#define GCHECKBOX_H
#include "../core/gcontrol.h"
#include "../../basics/cstring.h"
#include "../../basics/font.h"

enum CheckState { csUnchecked, csChecked, csIndeterminate };

class GCheckBox : public GControl {
public:
    GCheckBox(int x, int y, int w, int h, const char* text = "");

    void        setText          (const char* t);
    const char* text             () const { return const_cast<string&>(_text).c_str(); }
    void        setFont          (Gfont* f);
    Gfont*      font             () const { return _font; }

    void        setState         (CheckState s);
    CheckState  state            () const { return _state; }
    void        setChecked       (bool c) { setState(c ? csChecked : csUnchecked); }
    bool        checked          () const { return _state == csChecked; }

    void        setTextAlignment (int align);
    int         textAlignment    () const { return _textAlign; }

    Gsize preferredSize() const override;
    void  onPaint      (PaintContext& ctx) override;
    bool  onMouseDown  (int x, int y)     override;
    bool  onMouseUp    (int x, int y)     override;
    bool  onKeyDown    (int key)          override;
    void  onFocus      ()                 override;
    void  onBlur       ()                 override;

    WidgetCallback* toggled = 0;

private:
    string     _text;
    Gfont*     _font;
    CheckState _state;
    int        _textAlign;

    void toggle();
};

#endif
