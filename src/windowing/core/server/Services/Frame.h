#ifndef FRAME_H
#define FRAME_H
#include <basics/grect.h>
#include <basics/canvasPainter.h>
#include <basics/isurface.h>
#include "interface/ISharedMemory.h"

//Superficie sobre memoria compartida SHM; no posee el buffer.
class ShmSurface : public ISurface {
public:
    ShmSurface(int w, int h, int* buf) : _buf(buf), _w(w), _h(h) {}
    void*       data()             override { return _buf; }
    int         width()  const     override { return _w; }
    int         height() const     override { return _h; }
    int         stride() const     override { return _w; }
    PixelFormat format() const     override { return PF_ARGB8888; }
    void        invalidate(Grect&) override {}
    void        present()          override {}
    void        resizeBitmap(int w, int h) override { _w = w; _h = h; }
private:
    int* _buf; int _w, _h;
};

enum eFrameType {
    ftNone, ftWindow, ftMenu, ftToolBar, ftDesktop, ftOverlay
};

class Frame {
public:
    Grect frameRect, drawRect;
    eFrameType frameType;
    GcanvasPainter *painter;
    int keyShared;
    Frame(Grect rect);
    Frame(Grect rect, ISharedMemory* shm);
    void refreshRect(Grect &rect);
    //Polimorfismo minimo — evita casts (Window*) en hot paths (WM iterations).
    virtual bool isWindow() const { return false; }
    virtual int  id()      const { return -1; }
    //Opacity 0-255 usada por el Composer para blending de overlays no-Window.
    //Windows tienen su propio path (Window::opacity/renderMode) y NO consultan
    //este método. Default opaco = sin blend.
    virtual int  frameOpacity() const { return 255; }
    //Puntero crudo al inicio del SHM (incluye ShmWindowHeader); 0 si no hay SHM.
    //Usado por Composer::buildFrame para acceder dinamicamente al slot activo.
    const char* shmBase() const { return _shmBase; }
    virtual ~Frame();
private:
    ISharedMemory* _sharedMemory;   //owned; 0 si no hay SHM
    char*          _shmBase;        //alias NO owned al address del SHM; 0 si sin SHM

};

#endif
