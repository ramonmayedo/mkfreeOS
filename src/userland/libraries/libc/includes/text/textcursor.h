#ifndef TEXTCURSOR_H
#define TEXTCURSOR_H

class ITextSurface;

//Posicion de edicion sobre una superficie de texto. Coords ABSOLUTAS del
//surface (col, row). Genericos — usable en terminal, editor, forms.
//
//Sabe extender el surface (appendLine) cuando el cursor sale por el bottom.
//NO conoce viewport — la coordinacion "cursor sale del viewport -> scroll"
//la orquesta el consumer (Terminal via ensureVisible).
class TextCursor {
public:
    TextCursor(ITextSurface* surface);

    int  col()     const { return _col; }
    int  row()     const { return _row; }
    bool visible() const { return _visible; }
    void setVisible(bool v) { _visible = v; }

    void set(int col, int absRow);
    void move(int dCol, int dRow);
    //Avanza una posicion (++col; si col >= surface.cols wrap a col=0, row++).
    //Extiende surface con appendLine si row sale del bottom.
    void advance();
    void newline();
    void carriageReturn() { _col = 0; }
    void backspace()      { if (_col > 0) _col--; }

    //Shift para el DiscardCb del surface — Terminal lo llama tras el discard.
    void shiftBy(int n);

private:
    void clamp();
    ITextSurface* _surface;
    int  _col, _row;
    bool _visible;
};

#endif
