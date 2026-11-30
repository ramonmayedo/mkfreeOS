#ifndef IANSITARGET_H
#define IANSITARGET_H

//Target de un AnsiParser: operaciones que el parser invoca sobre el sistema
//consumer (terminal, log viewer). El parser NO conoce grid, cursor, ni
//pixeles — solo llama estos metodos. El consumer los traduce a operaciones
//sobre su modelo (grid + view + cursor).
class IAnsiTarget {
public:
    virtual ~IAnsiTarget() {}
    virtual void putChar(char ch, int fg, int bg) = 0;   //en cursor actual; avanza cursor
    virtual void newline() = 0;
    virtual void carriageReturn() = 0;
    virtual void backspace() = 0;
    virtual void setCursor(int col, int viewRow) = 0;    //coords viewport (0-based)
    virtual void clearScreen(int fg, int bg) = 0;
};

#endif
