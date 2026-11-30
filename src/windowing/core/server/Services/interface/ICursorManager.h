#ifndef ICURSORMANAGER_H
#define ICURSORMANAGER_H
#include <basics/gpoint.h>
#include "../../Composer/Cursor.h"

//El cursor no es damage — vive en su propio subsistema. Hoy lo implementa
//Composer por convenience (guarda cursor + pinta), manana puede ser un
//CursorManager independiente entre InputServer y Composer.
class ICursorManager {
public:
    virtual ~ICursorManager() {}
    virtual void   setCursor(eCursorType c) = 0;
    virtual Gpoint cursorPosition()         = 0;
};

#endif
