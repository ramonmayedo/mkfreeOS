#include "PrimaryVideoOutput.h"
#include <unistd.h>
#include <graphics.h>   //VideoMode, SvideoArea, VIDEO_*
#include <sys/ioctl.h>

PrimaryVideoOutput::PrimaryVideoOutput() {
    _fd = open("dev/video/primary0", 0);
}

PrimaryVideoOutput::~PrimaryVideoOutput() {
    if (_fd >= 0) close(_fd);
}

bool PrimaryVideoOutput::setMode(int width, int height, int bpp) {
    VideoMode mode = { (u32) width, (u32) height, (u32) bpp, 0 };
    return ioctl(_fd, VIDEO_SET_MODE, &mode) == 0;
}

void PrimaryVideoOutput::present(int* buffer, Grect area, int srcStride) {
    //Composer siempre pasa el back buffer completo como source; area está en
    //coords de pantalla. trueLeft/trueTop = offset dentro del buffer.
    //El heuristico viejo `srcStride == area.width()` (rama "tight buffer")
    //fue diseñado para un blit del sprite del cursor directo al HW, path que
    //ya no existe — Gcomposer blenda el cursor sobre el back buffer y llama
    //present() una sola vez por damage rect. La heuristica desalineaba
    //cualquier damage rect con `width == screen.width` (p.ej. ventana ancho
    //máximo redimensionándose), leyendo desde (0,0) en vez del origen real.
    SvideoArea sva;
    sva.area       = buffer;
    sva.left       = area.left();
    sva.top        = area.top();
    sva.width      = area.width();
    sva.height     = area.height();
    sva.trueLeft   = area.left();
    sva.trueTop    = area.top();
    sva.trueWidth  = srcStride;
    //Fue `area.top() + area.height()` — mezcla coord con dimension. Kernel actual
    //(CpuRenderer::blit) ignora trueHeight, pero el valor original era un smell.
    sva.trueHeight = area.height();
    ioctl(_fd, VIDEO_PAINT_AREA, &sva);
}
