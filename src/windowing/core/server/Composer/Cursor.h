#ifndef CURSOR_H
#define CURSOR_H
#include <basics/grect.h>
#include <basics/gbitmap.h>
#include <graphics.h>

enum eCursorType {
    ctArrow=0, ctResizeDiagonalLeft, ctResizeVertical, ctResizeDiagonalRight,
    ctResizeHorizontal,
    ctCount   //sentinela — usar para dimensionar arrays de cursores
};

class Gcursor {
public:
    Gcursor(const char *fileName);
    Gcursor(const char *fileName, int dx, int dy);
    SvideoArea areaCursor;
    GgraphicsBitmap *cursorBitmap;
    int corX, corY;
private:
    
};

#endif

