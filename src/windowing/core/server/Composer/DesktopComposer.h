#ifndef DESKTOPCOMPOSER_H
#define DESKTOPCOMPOSER_H
#include <basics/grect.h>
#include "RenderFrame.h"   // RenderWindow

//Capa de composicion del desktop (fondo). Blitea el contentPixels del
//snapshot al back buffer con BitmapBlitter::copy. La estructura queda
//como hook para futuras features (wallpaper animado, blur, slideshow).
class DesktopComposer {
public:
    DesktopComposer();
    ~DesktopComposer();
    //Compone el desktop sobre dest (back buffer), clipeado al damageRect.
    //destStride = row-width del back buffer (screen.width()).
    void composeDesktop(const RenderWindow& rw, int* dest, int destStride,
                        const Grect& damageRect);
};

#endif
