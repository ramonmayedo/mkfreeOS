#include "text/ansiparser.h"

//Palette ANSI 16 colores (formato 0x00RRGGBB).
static const int ansiPalette[16] = {
    0x00000000, 0x00AA0000, 0x0000AA00, 0x00AA5500,
    0x000000AA, 0x00AA00AA, 0x0000AAAA, 0x00AAAAAA,
    0x00555555, 0x00FF5555, 0x0055FF55, 0x00FFFF55,
    0x005555FF, 0x00FF55FF, 0x0055FFFF, 0x00FFFFFF
};

AnsiParser::AnsiParser(IAnsiTarget* target, int defaultFg, int defaultBg)
    : _target(target),
      _state(0), _paramCount(0), _accum(0),
      _defFg(defaultFg), _defBg(defaultBg),
      _curFg(defaultFg), _curBg(defaultBg) {
    for (int i = 0; i < 8; i++) _params[i] = 0;
}

void AnsiParser::reset() {
    _state = 0; _paramCount = 0; _accum = 0;
}

void AnsiParser::setDefaultColors(int fg, int bg) {
    _defFg = fg; _defBg = bg;
    _curFg = fg; _curBg = bg;
}

void AnsiParser::dispatch(char finalChar) {
    if (finalChar == 'H') {
        int row = (_paramCount >= 1 && _params[0] > 0) ? _params[0] - 1 : 0;
        int col = (_paramCount >= 2 && _params[1] > 0) ? _params[1] - 1 : 0;
        _paramCount = 0;
        if (_target) _target->setCursor(col, row);
        return;
    }
    if (finalChar == 'J') {
        int mode = (_paramCount >= 1) ? _params[0] : 0;
        _paramCount = 0;
        if (mode == 2 && _target) _target->clearScreen(_curFg, _curBg);
        return;
    }
    if (finalChar != 'm') { _paramCount = 0; return; }
    if (_paramCount == 0) { _params[0] = 0; _paramCount = 1; }
    for (int i = 0; i < _paramCount; i++) {
        int p = _params[i];
        if      (p == 0)                     { _curFg = _defFg; _curBg = _defBg; }
        else if (p >= 30  && p <= 37)          _curFg = ansiPalette[p - 30];
        else if (p >= 40  && p <= 47)          _curBg = ansiPalette[p - 40];
        else if (p >= 90  && p <= 97)          _curFg = ansiPalette[p - 90  + 8];
        else if (p >= 100 && p <= 107)         _curBg = ansiPalette[p - 100 + 8];
    }
    _paramCount = 0;
}

void AnsiParser::feed(char c) {
    if (_state == 1) {
        if (c == '[') { _state = 2; _paramCount = 0; _accum = 0; return; }
        _state = 0;
    }
    if (_state == 2) {
        if (c >= '0' && c <= '9') { _accum = _accum * 10 + (c - '0'); return; }
        if (c == ';') {
            if (_paramCount < 8) _params[_paramCount++] = _accum;
            _accum = 0; return;
        }
        if ((c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z')) {
            if (_paramCount < 8) _params[_paramCount++] = _accum;
            _accum = 0;
            dispatch(c);
            _state = 0;
            return;
        }
        _state = 0;
        return;
    }
    if (c == 0x1B) { _state = 1; return; }

    if (!_target) return;
    if (c == '\n')      _target->newline();
    else if (c == '\r') _target->carriageReturn();
    else if (c == '\b') _target->backspace();
    else                _target->putChar(c, _curFg, _curBg);
}
