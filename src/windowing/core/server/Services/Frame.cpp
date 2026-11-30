#include "Frame.h"
#include "WindowServer.h"
#include <mkfreewire.h>   //ShmWindowHeader — para calcular offset del SHM

extern WindowServer * windowServer;

Frame::Frame(Grect rect) {
    frameType     = ftNone;
    drawRect      = rect;
    frameRect     = Grect(0, 0, rect.width(), rect.height());
    painter       = new GcanvasPainter(new GgraphicsBitmap(rect.width(), rect.height()));
    keyShared     = 0;
    _sharedMemory = 0;
    _shmBase      = 0;
}

Frame::Frame(Grect rect, ISharedMemory* shm) {
    frameType     = ftNone;
    drawRect      = rect;
    frameRect     = Grect(0, 0, rect.width(), rect.height());
    _sharedMemory = shm;
    keyShared     = shm ? shm->key() : 0;
    _shmBase      = shm ? (char*)shm->address() : 0;
    if (shm && shm->address()) {
        //SHM layout: [ShmWindowHeader 16B][Slot0][Slot1]. El painter apunta al
        //inicio del Slot0 (saltamos el header). El compositor usa _shmBase para
        //leer front y seleccionar el slot activo en buildFrame.
        int* slot0 = (int*)((char*)shm->address() + sizeof(ShmWindowHeader));
        painter = new GcanvasPainter(
            new ShmSurface(rect.width(), rect.height(), slot0));
    } else {
        painter = 0;
    }
}

void Frame::refreshRect(Grect& rect) {
    windowServer->composer->drawRectDirty(this, rect);
}

Frame::~Frame() {
    if (_sharedMemory) {
        _sharedMemory->detach();   //desvincula SHM del servidor (shmdt propio proceso)
        delete _sharedMemory;
        _sharedMemory = 0;
    }
}
