#ifndef GLABEL_H
#define GLABEL_H
#include "../core/gwidget.h"
#include "../../basics/cstring.h"
#include "../../basics/font.h"

//Widget de texto estático: no focusable, no interactivo.
//Hereda GWidget directamente (no GControl) — solo muestra texto.
class GLabel : public GWidget {
public:
    GLabel(int x, int y, int w, int h,
           const char* text = "", Gfont* font = nullptr);

    void        setText     (const char* t);
    //c_str() no es const en la API heredada — cast seguro (solo lee)
    const char* text        () const { return const_cast<string&>(_text).c_str(); }
    void        setFont     (Gfont* f);
    Gfont*      font        () const { return _font; }
    //Alineacion de texto: valores de TextAlignment (font.h)
    //  talignTopLeft, talignCenter, talignCenterTop, etc.
    void        setAlignment(int align);
    int         alignment   () const { return _align; }

    void setWordWrap(bool w);
    bool wordWrap   () const { return _wordWrap; }

    Gsize preferredSize() const override;
    void  onPaint(PaintContext& ctx) override;

private:
    string _text;
    Gfont* _font;   //no owned
    int    _align;
    bool   _wordWrap;
};

#endif
