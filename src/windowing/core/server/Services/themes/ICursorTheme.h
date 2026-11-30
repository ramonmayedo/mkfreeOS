#ifndef ICURSORTHEME_H
#define ICURSORTHEME_H
#include "../../Composer/Cursor.h"

//Tema de cursores. Proporciona el `Gcursor` correspondiente a cada
//`eCursorType`. Owned externamente por WindowServer; Composer solo
//consulta.
class ICursorTheme {
public:
    virtual ~ICursorTheme() {}
    virtual Gcursor* cursor(eCursorType type) = 0;
};

#endif
