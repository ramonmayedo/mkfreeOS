#ifndef CLASSICCURSORTHEME_H
#define CLASSICCURSORTHEME_H
#include "ICursorTheme.h"

//Tema de cursores clasico: PNGs en a/kernel/cursors/. Owna los Gcursor
//que crea — los borra en el dtor.
class ClassicCursorTheme : public ICursorTheme {
public:
    ClassicCursorTheme();
    ~ClassicCursorTheme();
    Gcursor* cursor(eCursorType type) override;
private:
    Gcursor* _cursors[ctCount];
};

#endif
