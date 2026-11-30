#include "WindowSurface.h"
#include <CClient/CClient.h>
#include <mkfreewire.h>   //ShmWindowHeader — protocolo SWAP doble slot
#include <memory.h>       //memcpy

WindowSurface::WindowSurface(CClient* client, int wid,
                             int* pixels, int width, int height, int stride,
                             char* shmBase, int slotBytes) {
    _client   = client;
    _wid      = wid;
    _pixels   = pixels;
    _width    = width;
    _height   = height;
    _stride   = stride;
    _shmBase  = shmBase;
    _slotBytes= slotBytes;
}

void* WindowSurface::data() {
    if (!_shmBase) return _pixels;
    //Dinamico: retorna el slot activo segun hdr->front. Asi BufferedSurface::present()
    //siempre copia al slot que lee el server — incluso despues de un SWAP.
    const ShmWindowHeader* hdr = (const ShmWindowHeader*) _shmBase;
    return (char*)_shmBase + sizeof(ShmWindowHeader) + hdr->front * _slotBytes;
}

void WindowSurface::invalidate(Grect& rect) {
    _dirty.add(rect);
    if (_dirty.count() >= DamageRegion::MAX_RECTS)
        _dirty.collapseTo(Grect(0, 0, _width, _height));
}

void WindowSurface::present() {
    if (_dirty.empty()) return;
    //Copia contigua a stack para enviar como un unico payload batch. Max 32
    //rects * 16 bytes = 512 B — safe en el stack del event loop.
    Grect rects[DamageRegion::MAX_RECTS];
    int n = _dirty.count();
    for (int i = 0; i < n; i++) rects[i] = _dirty.get(i);
    //Un solo mkfree_msg + un solo payload contiguo: 2 syscalls totales sin
    //importar N (vs 2N con el singular invalidate() del path legacy).
    _client->invalidateRects(_wid, rects, n);
    _dirty.clear();
}

void WindowSurface::swapToBack(const int* src, int w, int h) {
    if (!_shmBase || !src) return;
    ShmWindowHeader* hdr = (ShmWindowHeader*) _shmBase;
    int back = 1 - hdr->front;
    int* backSlot = (int*)(_shmBase + sizeof(ShmWindowHeader) + back * _slotBytes);
    //Copia el buffer local del cliente al back slot. stride = w (mismo en ambos).
    memcpy(backSlot, src, (unsigned)(w * h) * sizeof(int));
    _client->swapBuffer(_wid);
}
