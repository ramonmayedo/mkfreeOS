#ifndef RENDERSURFACE_H
#define RENDERSURFACE_H
#include <basics/canvasPainter.h>
#include <basics/gbitmap.h>
#include "../Services/interface/ISynchronization.h"

//Recurso grafico refcounted. Owner inicial: quien lo construye (refcount=1).
//acquire() antes de guardar un puntero externo; release() al terminarlo.
//Cuando refcount llega a 0, se destruye solo.
//
//IMutex* interno protege acquire/release: dos threads pueden llamar
//release() concurrentemente (EventDispatcher via releaseWindowDecoRef y
//render thread via ~RenderFrame). La impl concreta (POSIX, spinlock)
//se inyecta via ISynchronization* en el ctor.
class RenderSurface {
public:
    RenderSurface(int width, int height, ISynchronization* sync) : _refCount(1) {
        _refMutex = sync->createMutex();
        _painter  = new GcanvasPainter(new GgraphicsBitmap(width, height));
    }

    void acquire() {
        _refMutex->lock();
        _refCount++;
        _refMutex->unlock();
    }

    void release() {
        _refMutex->lock();
        int rem = --_refCount;
        _refMutex->unlock();
        if (rem == 0) delete this;
    }

    GcanvasPainter* painter() const { return _painter; }
    int*  data()   const { return (int*)_painter->canvas->data(); }
    int   width()  const { return _painter->canvas->width();      }
    int   height() const { return _painter->canvas->height();     }

private:
    ~RenderSurface() {
        delete _refMutex;
        delete _painter;
    }

    GcanvasPainter* _painter;
    int             _refCount;
    IMutex*         _refMutex;   //owned
};

#endif
