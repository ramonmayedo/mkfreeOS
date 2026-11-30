#ifndef IINPUTCONTEXT_H
#define IINPUTCONTEXT_H

#include <basics/gpoint.h>

class IInputContext {
public:
    virtual ~IInputContext() {}
    virtual void   moveCursor(int dx, int dy) = 0;
    virtual Gpoint cursorPosition()           = 0;
};

#endif
