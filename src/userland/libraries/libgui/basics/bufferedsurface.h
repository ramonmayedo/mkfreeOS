#ifndef BUFFEREDSURFACE_H
#define BUFFEREDSURFACE_H
#include "isurface.h"
#include "damageregion.h"

//Decorador de ISurface que añade doble buffer client-side.
//
//Envuelve una ISurface subyacente (típicamente WindowSurface sobre SHM
//del server). El propio BufferedSurface alloca un buffer LOCAL en heap
//del cliente donde pintan los widgets — invisible al server.
//
//`present()`:
//  1. Copia los rects dirty del _local al underlying->data().
//  2. Propaga los rects como invalidate() al underlying + present().
//
//Efecto: el server ve el frame ya completo por rect, atómicamente —
//sin ver pintado incremental → sin parpadeo durante resize/repaint.
//
//Ownership: BufferedSurface OWNS el underlying (dtor lo libera). El
//caller que construye BufferedSurface transfiere ownership.
class BufferedSurface : public ISurface {
public:
    BufferedSurface(ISurface* underlying);
    ~BufferedSurface();

    void*       data()          override { return _local; }
    int         width()  const  override { return _underlying->width(); }
    int         height() const  override { return _underlying->height(); }
    int         stride() const  override { return _underlying->stride(); }
    PixelFormat format() const  override { return _underlying->format(); }
    void invalidate(Grect& rect) override;
    void present() override;
    //Protocolo SWAP: armSwap() suprime present() hasta swapReady(). swapReady()
    //copia _local al back slot del SHM via underlying->swapToBack y limpia dirty.
    void armSwap()   override;
    void swapReady() override;

private:
    ISurface*    _underlying;   //owned
    int*         _local;        //heap del cliente; owned
    DamageRegion _dirty;
    bool         _swapArmed;    //true = present() suprimido; espera swapReady()
};

#endif
