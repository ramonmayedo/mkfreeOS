#include "ClassicCursorTheme.h"

ClassicCursorTheme::ClassicCursorTheme() {
    for (int i = 0; i < ctCount; i++) _cursors[i] = 0;
    _cursors[ctArrow]               = new Gcursor("a/kernel/cursors/arrow.png");
    _cursors[ctResizeDiagonalRight] = new Gcursor("a/kernel/cursors/resizeDR.png", -2, -2);
    _cursors[ctResizeVertical]      = new Gcursor("a/kernel/cursors/resizeV.png",   0, -2);
    _cursors[ctResizeHorizontal]    = new Gcursor("a/kernel/cursors/resizeH.png",  -2,  0);
    _cursors[ctResizeDiagonalLeft]  = new Gcursor("a/kernel/cursors/resizeDL.png", -2, -2);
}

ClassicCursorTheme::~ClassicCursorTheme() {
    for (int i = 0; i < ctCount; i++)
        if (_cursors[i]) delete _cursors[i];
}

Gcursor* ClassicCursorTheme::cursor(eCursorType t) {
    if (t < 0 || t >= ctCount) return 0;
    return _cursors[t];
}
