#ifndef WINDOWMANAGER_H
#define WINDOWMANAGER_H
#include <basics/list.h>
#include "../Services/Frame.h"
#include "../Services/windows/Window.h"
#include "../Services/desktop/Menu.h"
#include "../Services/windows/windowEvent.h"
#include "../Services/interface/IWindowStack.h"

class ICompositorSink;
class ICursorManager;
class WindowEventBus;
class Desktop;

//Duenio de la lista de frames y del estado de foco. NO conoce Composer por
//tipo concreto: emite invalidaciones via ICompositorSink y consulta/setea el
//cursor via ICursorManager.
//
//Contrato de threading: NO toma locks por dentro. El caller (reader
//thread, dispatcher, render) es responsable de tomar el lock global del
//server antes de invocar cualquier metodo que mute estado.
//
//Estado interno:
// - _zOrder   : orden visible (top al final); usado por hit-test y compositor.
// - _registry : lookup por id — solo Window (no menus/desktop/toolbar).
// - _minWindows: ventanas minimizadas fuera del zOrder pero vivas.
class WindowManager : public IWindowStack {
public:
    //Constructor toma eventBus como dependencia obligatoria (DI puro — no
    //hay ciclo con el bus). Sin bus las emisiones serian no-op silenciosas,
    //un bug latente muy sutil. Los setters restantes existen SOLO para
    //resolver el ciclo estructural WM↔composer.
    explicit WindowManager(WindowEventBus* bus);
    ~WindowManager();

    //IWindowStack — vista de solo-lectura del zOrder para el compositor.
    int     count() const override;
    Frame* getFrame(int index) override;
    int     indexOf(Frame* frame) override;

    //Wire-up del ciclo WM↔composer (no se puede colapsar via ctor: el
    //composer YA necesita WindowManager* en su propio ctor — pasar composer
    //al WM en ctor seria circular). Se llaman UNA VEZ inmediatamente
    //despues de construir el composer, en el ctor del server. NO invocar
    //post-init desde runtime — muta el pipeline a mitad de vida.
    void setCompositorSink(ICompositorSink* sink);
    void setCursorManager(ICursorManager* cur);
    //Desktop se crea en onActivate() tras construir el server — setter
    //semanticamente correcto (creacion diferida).
    void setDesktop(Desktop* d);

    //Inserta un frame singleton (desktop/toolbar) directo al zOrder, sin
    //registrarlo en _registry (no es una Window con id).
    void addFrame(Frame* frame);

    //Ciclo de vida — API canonica.
    int      createWindow(Window* window);
    void     show(int id);         //restore desde minimizadas + activar
    void     hide(int id);         //fuera del zOrder sin destruir
    void     minimize(int id);
    void     maximize(int id);     //stub — el resize lo hace Window::maximized()
    void     close(int id);
    Window* findById(int id);     //antes getWindow

    //Acciones semanticas sobre una ventana. Todos los path que quieren
    //cerrar/minimizar/maximizar/restaurar (deco buttons, menu titulo,
    //atajos de teclado, IPC futuro) deben llamar aqui. Punto unico para
    //politica, logging, eventos y futuros pre-checks.
    void     requestClose   (Window* w);
    void     requestMinimize(Window* w);
    void     requestMaximize(Window* w);
    void     requestRestore (Window* w);

    //Foco / activacion.
    Frame* activeWindow() const;
    Frame* activeMenu()   const;
    void    setActiveWindow(Frame* w);
    void    setActiveMenu(Frame* m);
    void    activate(Frame* frame);  // activa el frame, actualiza el foco, reordena el Z-order y solicita

    //Hit testing — puro; NO muta estado.
    Frame* hitTest(Gpoint& point);
    Frame* hitTestOnly(Gpoint& point);

    //Menus.
    void apendMenu(Menu* menu);
    void closeMenu();

    //Overlays transitorios (previews de hover, tooltips). NO tocan `_active`
    //ni el ciclo de foco/click — pura inserción/borrado en el zOrder + damage.
    //El caller (MainToolBar hover preview) sigue siendo dueño del Frame*.
    void addOverlay(Frame* f);
    void removeOverlay(Frame* f);

private:
    //Utilidad interna — evita duplicar el patron remove+insert(count-1) en 4 sitios.
    void bringToFront(Frame* frame);
    //Overload para uso por punteros directos (evita 2do lookup).
    void minimizeFrame(Window* w);
    void closeFrame(Window* w);
    //Publica al bus si esta seteado; no-op si no.
    void emit(WindowEventType type, int windowId);

    Clist<Frame*>*  _zOrder;
    Clist<Frame*>*  _minWindows;
    //Lookup O(1) por wid. wid es secuencial desde 1 (_widSeq). null = slot libre.
    static const int MAX_WID = 512;
    Window*         _registry[MAX_WID];
    Frame*          _nullWindow;
    Frame*          _active;
    Frame*          _activeMenu;
    Desktop*        _desktop;
    ICompositorSink*     _damageSink;
    ICursorManager*  _cursor;
    WindowEventBus*  _bus;
    int              _widSeq;
};

#endif
