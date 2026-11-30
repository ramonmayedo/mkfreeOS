#include "WindowManager.h"
#include "../Services/interface/ICompositorSink.h"
#include "../Services/interface/ICursorManager.h"
#include "../Services/windows/WindowEventBus.h"
#include "../Services/windows/PlacementManager.h"
#include "../Services/desktop/Desktop.h"
#include "../Composer/Cursor.h"
#include <stdio.h>

WindowManager::WindowManager(WindowEventBus* bus) {
    _zOrder     = new Clist<Frame*>();
    _minWindows = new Clist<Frame*>();
    for (int i = 0; i < MAX_WID; i++) _registry[i] = 0;
    _nullWindow = new Frame(Grect(0, 0, 1, 1));
    _active     = _nullWindow;
    _activeMenu = 0;
    _desktop    = 0;
    //Sinks del composer se resuelven POST-ctor via wire-up (ciclo real
    //WM↔composer). Doc en el header.
    _damageSink = 0;
    _cursor     = 0;
    _bus        = bus;    //DI directo — sin ciclo, obligatorio
    _widSeq     = 1;
}

WindowManager::~WindowManager() {
    delete _zOrder;
    delete _minWindows;
    delete _nullWindow;
}

void WindowManager::setCompositorSink(ICompositorSink* sink) { _damageSink = sink; }
void WindowManager::setCursorManager(ICursorManager* c){ _cursor = c; }
void WindowManager::setDesktop(Desktop* d)            { _desktop = d; }

void WindowManager::emit(WindowEventType type, int windowId) {
    if (!_bus) return;
    WindowEvent ev = { type, windowId };
    _bus->publish(ev);
}

void    WindowManager::addFrame(Frame* frame)   { _zOrder->add(frame); }

//IWindowStack — delegacion en _zOrder.
int     WindowManager::count() const             { return _zOrder->count(); }
Frame* WindowManager::getFrame(int index)       { return _zOrder->getItem(index); }
int     WindowManager::indexOf(Frame* frame)    { return _zOrder->indexOf(frame); }

Frame* WindowManager::activeWindow() const { return _active; }
Frame* WindowManager::activeMenu()   const { return _activeMenu; }
void    WindowManager::setActiveWindow(Frame* w) { _active = w; }
void    WindowManager::setActiveMenu(Frame* m)   { _activeMenu = m; }

//--- helpers -----------------------------------------------------------------

void WindowManager::bringToFront(Frame* frame) {
    //insert(count-1) preserva el mainToolBar/desktop en top, replicando el
    //comportamiento historico. Ver createWindow para el mismo patron.
    _zOrder->remove(frame);
    _zOrder->insert(_zOrder->count() - 1, frame);
}

//--- ciclo de vida -----------------------------------------------------------

int WindowManager::createWindow(Window* window) {
    window->setWindowsId(_widSeq);
    _zOrder->insert(_zOrder->count() - 1, window);
    _registry[_widSeq] = window;
    _widSeq++;
    emit(WindowCreated, window->id());
    return 0;
}

Window* WindowManager::findById(int id) {
    if (id <= 0 || id >= MAX_WID) return 0;
    return _registry[id];
}

//--- foco / activacion -------------------------------------------------------

void WindowManager::activate(Frame* frame) {
    if (frame == 0 || frame == _nullWindow) return;
    if (frame->isWindow()) {
        bringToFront(frame);
        emit(WindowActivated, frame->id());
    }
    _active = frame;
    if (_damageSink) _damageSink->invalidateWindow(frame);
}

//--- transiciones de estado --------------------------------------------------

void WindowManager::show(int id) {
    //1) Buscar en minimizadas y restaurar.
    for (int i = 0; i < _minWindows->count(); i++) {
        Frame* f = _minWindows->getItem(i);
        if (f->isWindow() && f->id() == id) {
            printf("[WM]   from minWindows idx=%d\n", i);
            _minWindows->remove(f);
            _zOrder->insert(_zOrder->count() - 1, f);
            ((Window*) f)->windowState = wtNormal;
            _active = f;
            if (_damageSink) _damageSink->invalidateWindow(f);
            emit(WindowActivated, id);
            return;
        }
    }
    //2) Buscar en zOrder y traer al frente.
    for (int i = 0; i < _zOrder->count(); i++) {
        Frame* f = _zOrder->getItem(i);
        if (f->isWindow() && f->id() == id) {
            //klog("[WM]   from zOrder idx=", i);
            bringToFront(f);
            _active = f;
            if (_damageSink) _damageSink->invalidateWindow(f);
            emit(WindowActivated, id);
            return;
        }
    }
    //klog("[WM]   NOT FOUND id=", id);
}

void WindowManager::hide(int id) {
    Window* w = findById(id);
    if (!w) return;
    _zOrder->remove(w);
    if (_damageSink) _damageSink->invalidateAbove(w->drawRect);
    if (_active == w) _active = _zOrder->getFirst();
}

void WindowManager::minimize(int id) {
    Window* w = findById(id);
    if (!w) return;
    minimizeFrame(w);
}

void WindowManager::minimizeFrame(Window* w) {
    //Orden critico: primero mover fuera del zOrder para que invalidateAbove
    //no incluya la ventana al recomponer lo que estaba encima.
    _zOrder->remove(w);
    _minWindows->add(w);
    if (_damageSink) _damageSink->invalidateAbove(w->drawRect);
    _active = _zOrder->getFirst();
    emit(WindowMinimized, w->id());
}

void WindowManager::maximize(int /*id*/) {
    //Placeholder — Window::maximized() ya hace el resize (window.cpp). El WM
    //solo lo tracea eventualmente. Sin logica adicional por ahora.
}

void WindowManager::close(int id) {
    Window* w = findById(id);
    if (!w) return;
    closeFrame(w);
}

//API semantica. Hoy delegan trivialmente en Window, pero son el punto donde
//iran policy checks (esWindowCloseRequest, guardado sin confirmar, etc).
void WindowManager::requestClose   (Window* w) { if (w) w->close();     }
void WindowManager::requestMinimize(Window* w) { if (w) w->minimized(); }
void WindowManager::requestMaximize(Window* w) { if (w) w->maximized(); }
void WindowManager::requestRestore (Window* w) { if (w) w->restore();   }

void WindowManager::closeFrame(Window* w) {
    int wid = w->id();
    //Orden: mover fuera de las listas primero, despues damage, despues emitir.
    //Se captura wid antes por si algun listener referencia el id post-remove.
    _zOrder->remove(w);
    _registry[w->id()] = 0;
    if (_damageSink) _damageSink->invalidateAbove(w->drawRect);
    _active = _zOrder->getFirst();
    emit(WindowClosed, wid);
}

//--- hit testing (puro) ------------------------------------------------------

Frame* WindowManager::hitTest(Gpoint& point) {
    for (int i = _zOrder->count() - 1; i >= 0; i--) {
        Frame* f = _zOrder->getItem(i);
        if (f->drawRect.contains(point)) return f;
    }
    return _nullWindow;
}

Frame* WindowManager::hitTestOnly(Gpoint& point) {
    for (int i = _zOrder->count() - 1; i >= 0; i--) {
        Frame* f = _zOrder->getItem(i);
        if (f->drawRect.contains(point)) {
            if (f->isWindow()) return f;
        }
    }
    if (_cursor) _cursor->setCursor(ctArrow);
    return _nullWindow;
}

//--- menus -------------------------------------------------------------------

void WindowManager::apendMenu(Menu* menu) {
    if (_active && _active != menu)
        _zOrder->add(menu);

    if (!_desktop) return;
    Gpoint cursor = _cursor ? _cursor->cursorPosition() : Gpoint(0, 0);
    Gpoint pos    = PlacementManager::placePopup(cursor, Gsize(menu->width, menu->height), _desktop->drawRect);
    menu->drawRect.setx(pos.x());
    menu->drawRect.sety(pos.y());

    _active = menu;
    if (_damageSink) _damageSink->invalidateWindow(menu);
}

void WindowManager::closeMenu() {
    if (!_active) return;
    _zOrder->remove(_active);
    if (_damageSink) _damageSink->invalidateRegion(_active->drawRect);
    _active = _desktop;
}

//--- overlays transitorios (hover previews, tooltips) ------------------------

void WindowManager::addOverlay(Frame* f) {
    if (!f) return;
    _zOrder->add(f);
    if (_damageSink) _damageSink->invalidateWindow(f);
}

void WindowManager::removeOverlay(Frame* f) {
    if (!f) return;
    _zOrder->remove(f);
    if (_damageSink) _damageSink->invalidateRegion(f->drawRect);
}
