#ifndef WINDOWOBJECT_H
#define WINDOWOBJECT_H
#include "IServerObject.h"

class Window;
class WindowService;
class SharedMemoryObject;

//Handle per-cliente que envuelve una Window + su SharedMemoryObject
//asociado. `command()` implementa el switch por eWindowOpcode (F3).
//`destroy()` libera la ventana + release() del SHM (fixea leak F1170).
class WindowObject : public IServerObject {
public:
    //`shm` con refcount=1 al llegar (recien construido). WindowObject
    //asume esa ref — no llama retain(). El release() se hace en destroy().
    WindowObject(Window* win, WindowService* svc, SharedMemoryObject* shm);
    int  command(int opcode, const void* data, int size) override;
    const char* typeName() const override { return "window"; }

    Window* window() const { return _win; }

protected:
    void destroy() override;

private:
    Window*            _win;   //NOT owned aqui — destroy() delega en svc que hace delete
    WindowService*      _svc;   //NOT owned — vive en el server
    SharedMemoryObject* _shm;   //refcounted — release() en destroy()
};

#endif
