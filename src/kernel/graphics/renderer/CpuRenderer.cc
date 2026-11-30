#include "CpuRenderer.h"
#include "../../contracts/devices/IVideoDevice.h"   //IVideoDevice + VideoEntry

void CpuRenderer::clear(u32 color) {
    if (!device) return;
    VideoEntry* e = device->getEntry();
    if (!e || e->kind != VIDEO_GRAPHIC || e->framebuffer == 0) return;
    u32* fb = (u32*) e->framebuffer;
    u32  n  = (e->pitch / 4) * e->height;
    for (u32 i = 0; i < n; i++) fb[i] = color;
}

void CpuRenderer::setPixel(u32 x, u32 y, u32 color) {
    if (!device) return;
    VideoEntry* e = device->getEntry();
    if (!e || e->kind != VIDEO_GRAPHIC || e->framebuffer == 0) return;
    if (x >= e->width || y >= e->height) return;
    u32* fb = (u32*) e->framebuffer;
    fb[y * (e->pitch / 4) + x] = color;
}

u32 CpuRenderer::getPixel(u32 x, u32 y) {
    if (!device) return 0;
    VideoEntry* e = device->getEntry();
    if (!e || e->kind != VIDEO_GRAPHIC || e->framebuffer == 0) return 0;
    if (x >= e->width || y >= e->height) return 0;
    u32* fb = (u32*) e->framebuffer;
    return fb[y * (e->pitch / 4) + x];
}

void CpuRenderer::blit(u32 dstX, u32 dstY,
                      const void* src, u32 width, u32 height, u32 pitch) {
    if (!device || !src) return;
    VideoEntry* e = device->getEntry();
    if (!e || e->kind != VIDEO_GRAPHIC || e->framebuffer == 0) return;

    //Clip a los limites del framebuffer.
    if (dstX >= e->width || dstY >= e->height) return;
    u32 w = width;  if (dstX + w > e->width)  w = e->width  - dstX;
    u32 h = height; if (dstY + h > e->height) h = e->height - dstY;
    if (w == 0 || h == 0) return;

    u32 fbStride  = e->pitch / 4;
    u32 srcStride = pitch / 4;

    //Workaround QEMU `-vga std`: el dirty tracking paginado del display
    //pierde ocasionalmente la fila fronteriza al rect (arriba y abajo)
    //dejando una raya de 1px de contenido stale en la ventana de QEMU
    //aunque VRAM tenga los pixels correctos. Un read-modify-write de un
    //único pixel (volatile) fuerza a QEMU a marcar esa página como
    //dirty y re-renderizar la fila. No cambia el contenido visible.
    if (dstY > 0) {
        volatile u32* aboveRow = (volatile u32*) e->framebuffer
                               + (dstY - 1) * fbStride + dstX;
        aboveRow[0] = aboveRow[0];
    }

    u32* fbRow    = (u32*) e->framebuffer + dstY * fbStride + dstX;
    const u32* srcRow = (const u32*) src;
    for (u32 j = 0; j < h; j++) {
        for (u32 i = 0; i < w; i++) fbRow[i] = srcRow[i];
        fbRow  += fbStride;
        srcRow += srcStride;
    }

    //Contraparte inferior del workaround QEMU descrito arriba.
    if (dstY + h < e->height) {
        volatile u32* extraRow = (volatile u32*) fbRow;
        extraRow[0] = extraRow[0];
    }
}
