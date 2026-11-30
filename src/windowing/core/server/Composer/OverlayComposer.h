#ifndef OVERLAYCOMPOSER_H
#define OVERLAYCOMPOSER_H
#include <basics/grect.h>
#include "RenderFrame.h"   //RenderWindow

//Capa de composición para overlays (frameType=ftOverlay). En esta iteración
//es un fastCopy directo — mismo comportamiento que la rama default. Iter 3
//le agregará alpha blending (usando rw.renderMode/opacity) y shape/shadow.
class OverlayComposer {
public:
    OverlayComposer();
    ~OverlayComposer();
    void composeOverlay(const RenderWindow &rw, int *dest, int destStride,
                        const Grect &damageRect);
};

#endif
