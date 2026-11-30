#include "OverlayManager.h"
#include "Overlay.h"
#include "../WindowManager/WindowManager.h"

OverlayManager::OverlayManager(WindowManager *wm) {
    _wm      = wm;
    _active  = new Clist<Overlay *>();
}

OverlayManager::~OverlayManager() {
    //Shutdown: destruir todo overlay que quede. Cada uno primero se saca del
    //zOrder del WM (por si sigue insertado) y después se libera.
    while (_active->count()) {
        Overlay *o = _active->getItem(0);
        _active->remove(o);
        if (_wm) _wm->removeOverlay(o);
        delete o;
    }
    delete _active;
}

Overlay *OverlayManager::show(Overlay *o, Grect rect) {
    if (!o) return 0;
    //Reposicionar antes de insertar — el compositor toma drawRect al iterar.
    o->drawRect = rect;
    _wm->addOverlay(o);
    _active->add(o);
    return o;
}

void OverlayManager::hide(Overlay *o) {
    if (!o) return;
    if (_active->indexOf(o) < 0) return;   //idempotencia
    _active->remove(o);
    _wm->removeOverlay(o);
    //Callback pre-delete — permite a subclases nullificar aliases externos
    //(ej. MainToolBar::_launcher = 0) antes de que el overlay muera.
    o->onDismiss();
    delete o;
}

void OverlayManager::reposition(Overlay *o, Grect rect) {
    if (!o) return;
    if (_active->indexOf(o) < 0) return;
    //Damage del rect viejo (se descubre debajo lo que estaba tapado).
    _wm->removeOverlay(o);
    o->drawRect = rect;
    _wm->addOverlay(o);
}

Overlay *OverlayManager::hitTest(Gpoint pos) {
    //Topmost-first: recorremos _active al revés (últimos en show → más arriba).
    for (int i = _active->count() - 1; i >= 0; i--) {
        Overlay *o = _active->getItem(i);
        if (o->drawRect.contains(pos)) return o;
    }
    return 0;
}

void OverlayManager::dismissAllModal() {
    //Copia local: hide() muta _active mientras iteramos. Snapshot primero.
    int n = _active->count();
    if (n == 0) return;
    Overlay *snapshot[16];   //límite práctico — nunca hay tantos modales a la vez
    int m = 0;
    for (int i = 0; i < n && m < 16; i++) {
        Overlay *o = _active->getItem(i);
        if (o->isModal()) snapshot[m++] = o;
    }
    for (int i = 0; i < m; i++) hide(snapshot[i]);
}
