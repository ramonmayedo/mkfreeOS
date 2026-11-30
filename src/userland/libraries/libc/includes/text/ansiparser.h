#ifndef ANSIPARSER_H
#define ANSIPARSER_H

#include "itextparser.h"
#include "iansitarget.h"

//Parser VT100/ANSI subset. Consume bytes uno a uno via feed(c) y llama a
//metodos del IAnsiTarget inyectado. No conoce grid ni cursor — solo lo que
//IAnsiTarget expone.
//
//Reconoce:
//- CSI H : cursor position (row;col 1-based) → target.setCursor(col-1, row-1)
//- CSI J : erase in display (mode 2 = clear entire screen)
//- CSI m : SGR colors (0=reset, 30-37/40-47/90-97/100-107)
//- '\n', '\r', '\b', chars imprimibles
class AnsiParser : public ITextParser {
public:
    AnsiParser(IAnsiTarget* target, int defaultFg, int defaultBg);
    void feed(char c);
    void reset();
    void setDefaultColors(int fg, int bg);
    int  currentFg() const { return _curFg; }
    int  currentBg() const { return _curBg; }

private:
    void dispatch(char finalChar);
    IAnsiTarget* _target;
    int  _state;
    int  _params[8], _paramCount, _accum;
    int  _defFg, _defBg;
    int  _curFg, _curBg;
};

#endif
