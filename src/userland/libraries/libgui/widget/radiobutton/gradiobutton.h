#ifndef GRADIOBUTTON_H
#define GRADIOBUTTON_H
#include "../core/gcontrol.h"
#include "../../basics/cstring.h"
#include "../../basics/font.h"
#include "gradiogroup.h"

class GRadioButton : public GControl {
public:
    GRadioButton(int x, int y, int w, int h, const char* text = "");

    void        setText         (const char* t);
    const char* text            () const { return const_cast<string&>(_text).c_str(); }
    void        setFont         (Gfont* f);
    Gfont*      font            () const { return _font; }
    void        setChecked      (bool c);
    bool        checked         () const { return _checked; }
    void        setGroup        (GRadioGroup* g);

    void        setTextAlignment(int align);
    int         textAlignment   () const { return _textAlign; }

    Gsize preferredSize() const override;
    void  onPaint      (PaintContext& ctx) override;
    bool  onMouseDown  (int x, int y)     override;
    bool  onMouseUp    (int x, int y)     override;
    bool  onKeyDown    (int key)          override;
    void  onFocus      ()                 override;
    void  onBlur       ()                 override;

    WidgetCallback* toggled = 0;

private:
    string       _text;
    Gfont*       _font;
    bool         _checked;
    GRadioGroup* _group;
    int          _textAlign;

    void setCheckedDirect(bool c);
    void select();

    friend class GRadioGroup;
};

#endif
