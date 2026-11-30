#include "bufferedsurface.h"
#include <memory.h>   //memcpy (libc del proyecto)

BufferedSurface::BufferedSurface(ISurface* underlying)
    : _underlying(underlying), _local(0), _swapArmed(false) {
    if (!_underlying) return;
    //Alloca el buffer local del tamaño del underlying (stride × height).
    //Widgets pintan aquí; el memcpy en present() lo vuelca al underlying.
    _local = new int[_underlying->stride() * _underlying->height()];
}

BufferedSurface::~BufferedSurface() {
    if (_local) delete[] _local;
    delete _underlying;
}

void BufferedSurface::invalidate(Grect& rect) {
    //Acumula localmente — el underlying recibe los rects en present()
    //después del memcpy para que el server los vea completos.
    _dirty.add(rect);
    if (_dirty.count() >= DamageRegion::MAX_RECTS)
        _dirty.collapseTo(Grect(0, 0, _underlying->width(), _underlying->height()));
}

void BufferedSurface::armSwap() {
    _swapArmed = true;
}

void BufferedSurface::swapReady() {
    _swapArmed = false;
    //Copia _local al back slot via virtual (WindowSurface::swapToBack). El
    //back slot se convierte en front cuando el server procesa WINDOW_SWAP_BUFFER.
    _underlying->swapToBack((const int*)_local,
                             _underlying->width(), _underlying->height());
    _dirty.clear();
}

void BufferedSurface::present() {
    //Protocolo SWAP activo: suprimir copia hasta recibir EVENT_SWAP_READY.
    //El cliente ya pinto _local; esperamos que el server libere el back slot.
    if (_swapArmed) return;
    if (_dirty.empty()) return;

    int w      = _underlying->width();
    int h      = _underlying->height();
    int stride = _underlying->stride();
    int* dst   = (int*) _underlying->data();

    //Snapshot de rects para el loop de memcpy + propagar al underlying.
    Grect rects[DamageRegion::MAX_RECTS];
    int n = _dirty.count();
    for (int i = 0; i < n; i++) rects[i] = _dirty.get(i);

    //Copia _local → underlying por rect (con clamp a los bounds).
    for (int i = 0; i < n; i++) {
        const Grect& r = rects[i];
        int x0 = r.x() < 0 ? 0 : r.x();
        int y0 = r.y() < 0 ? 0 : r.y();
        int x1 = r.x() + r.width();  if (x1 > w) x1 = w;
        int y1 = r.y() + r.height(); if (y1 > h) y1 = h;
        int rw = x1 - x0;
        if (rw <= 0 || y1 <= y0) continue;
        for (int y = y0; y < y1; y++) {
            memcpy(dst    + y * stride + x0,
                   _local + y * stride + x0,
                   (unsigned) rw * sizeof(int));
        }
        //Propaga el rect al underlying para su damage — la próxima
        //llamada a underlying->present() lo enviará al server.
        Grect propagate = rects[i];
        _underlying->invalidate(propagate);
    }

    _underlying->present();
    _dirty.clear();
}
