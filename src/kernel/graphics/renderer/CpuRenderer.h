#ifndef CPURENDERER_H
#define CPURENDERER_H
#include "IRenderer.h"

class IVideoDevice;

//Renderer que dibuja directo sobre el framebuffer lineal (32bpp) del device.
//Bindeado a un IVideoDevice en construccion — todas las ops leen su
//getEntry() para localizar framebuffer/pitch/dimensiones.
class CpuRenderer : public IRenderer {
public:
    explicit CpuRenderer(IVideoDevice* dev) : device(dev) {}
    void clear   (u32 color)                      override;
    void setPixel(u32 x, u32 y, u32 color)        override;
    u32  getPixel(u32 x, u32 y)                   override;
    void blit    (u32 dstX, u32 dstY,
                  const void* src, u32 width, u32 height, u32 pitch) override;
private:
    IVideoDevice* device;
};

#endif
