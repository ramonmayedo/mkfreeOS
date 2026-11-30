#ifndef GBUTTON_H
#define GBUTTON_H
#include "../core/gcontrol.h"
#include "../../basics/cstring.h"
#include "../../basics/font.h"

//Control de boton: focusable, responde a mouse y teclado.
//El callback `clicked` (heredado de GWidget) se dispara al soltar dentro
//del widget o al presionar Space/Enter cuando tiene foco.
//_hovered, pressed(), hovered() y onMouseEnter/Leave son de GControl.
class GButton : public GControl {
public:
    GButton(int x, int y, int w, int h, const char* text = "");

    void        setText(const char* t);
    //c_str() no es const en la API heredada — cast seguro (solo lee)
    const char* text()  const { return const_cast<string&>(_text).c_str(); }
    void        setFont(Gfont* f);
    Gfont*      font()  const { return _font; }

    Gsize preferredSize() const override;
    void  onPaint  (PaintContext& ctx) override;
    bool  onMouseDown(int x, int y)   override;
    bool  onMouseUp  (int x, int y)   override;
    bool  onKeyDown  (int key)        override;
    void  onFocus    ()               override;
    void  onBlur     ()               override;

private:
    string _text;
    Gfont* _font;   //no owned
};

#endif
