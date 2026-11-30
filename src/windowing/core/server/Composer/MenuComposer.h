#ifndef MENUCOMPOSER_H
#define MENUCOMPOSER_H
#include <basics/grect.h>
#include "RenderFrame.h"   // RenderWindow

//Capa de composicion de menus. Sin estado — blitea el contentPixels del
//snapshot al back buffer con fastCopy fila-a-fila. La estructura queda como
//hook para futuras features (shadow, rounded corners, animacion open/close)
//sin tocar Composer.
class MenuComposer {
public:
    MenuComposer();
    ~MenuComposer();
    //Compone UN menu sobre dest (back buffer), clipeado al damageRect.
    //destStride = row-width del back buffer (screen.width()).
    void composeMenu(const RenderWindow& rw, int* dest, int destStride,
                     const Grect& damageRect);
};

#endif
