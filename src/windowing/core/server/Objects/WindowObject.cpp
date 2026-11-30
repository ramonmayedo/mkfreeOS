#include "WindowObject.h"
#include "SharedMemoryObject.h"
#include "../Services/windows/Window.h"
#include "../Services/windows/WindowService.h"
#include "../Services/WindowServer.h"   //g_stateMutex, windowServer, composer
#include <mkfreewire.h>
#include <commands.h>     //eWindowOpcode

extern WindowServer* windowServer;

WindowObject::WindowObject(Window* win, WindowService* svc, SharedMemoryObject* shm)
    : _win(win), _svc(svc), _shm(shm) {}

int WindowObject::command(int opcode, const void* data, int size) {
    if (!_win || !_svc) return -1;
    int wid = _win->wid;
    switch (opcode) {
        case WINDOW_SHOW:
            _svc->showWindow(wid);
            return 0;
        case WINDOW_RESIZE:
            _svc->resizeWindow(wid);
            return 0;
        case WINDOW_ACK_RESIZE: {
            if (size < (int) sizeof(int)) return -1;
            int seq = *(const int*) data;
            _svc->commitClientResize(wid, seq);
            return 0;
        }
        case WINDOW_SET_OPACITY: {
            if (size < (int) sizeof(int)) return -1;
            int opacity = *(const int*) data;
            _svc->setOpacity(wid, opacity);
            return 0;
        }
        case WINDOW_SET_CAPTION: {
            char tmp[192];
            int n = size < (int) sizeof(tmp) - 1 ? size : (int) sizeof(tmp) - 1;
            for (int i = 0; i < n; i++) tmp[i] = ((const char*) data)[i];
            tmp[n] = 0;
            _svc->setCaption(wid, tmp);
            return 0;
        }
        case WINDOW_SET_ICON: {
            char tmp[192];
            int n = size < (int) sizeof(tmp) - 1 ? size : (int) sizeof(tmp) - 1;
            for (int i = 0; i < n; i++) tmp[i] = ((const char*) data)[i];
            tmp[n] = 0;
            _svc->setIconPath(wid, tmp);
            return 0;
        }
        case WINDOW_SWAP_BUFFER: {
            //Protocolo SWAP: cliente copio pixels al back slot y pide que el
            //server lo promueva a front. Corremos bajo g_stateMutex (via
            //EventDispatcher → dispatch → executeCommnd) — seguro frente a
            //buildFrame que tambien lee hdr->front bajo el mismo mutex.
            ShmWindowHeader* hdr = (ShmWindowHeader*) _win->shmBase();
            if (hdr) {
                hdr->front = 1 - hdr->front;
                windowServer->composer->invalidateWindow(_win);
            }
            return 0;
        }
    }
    return -1;
}

void WindowObject::destroy() {
    if (_win && _svc) {
        //Pasa Window* directamente — sin lookup por id en el WM. Funciona
        //tanto si la ventana sigue registrada (proceso muerto sin X) como si
        //ya fue desregistrada por Window::close() (boton X).
        _svc->destroyWindow(_win);
        _win = 0;
    }
    if (_shm) {
        _shm->release();
        _shm = 0;
    }
    delete this;
}
