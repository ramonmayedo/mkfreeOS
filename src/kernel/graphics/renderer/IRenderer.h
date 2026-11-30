#ifndef IRENDERER_H
#define IRENDERER_H
#include "../../defines/types.h"

//Renderer 2D sobre un device de video. La implementacion (CPU/GPU) queda
//encapsulada — el caller no distingue. Cada instancia esta bindeada a UN
//IVideoDevice concreto (recibido en construccion) — cero device* en cada metodo.
class IRenderer {
public:
    virtual ~IRenderer() {}
    virtual void clear   (u32 color)                     = 0;
    virtual void setPixel(u32 x, u32 y, u32 color)       = 0;
    virtual u32  getPixel(u32 x, u32 y)                  = 0;
    //Blit rect (w,h) desde src (con `pitch` bytes/linea) al framebuffer del
    //device en la posicion (dstX, dstY).
    virtual void blit(u32 dstX, u32 dstY,
                      const void* src, u32 width, u32 height, u32 pitch) = 0;
};

#endif
