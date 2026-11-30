#ifndef OVERLAYMANAGER_H
#define OVERLAYMANAGER_H
#include <basics/grect.h>
#include <basics/list.h>

class Overlay;
class WindowManager;

//Manager del ciclo de vida + posicionamiento de overlays (previews, tooltips,
//notificaciones). Delega la inserción en la zOrder al WindowManager (usa
//addOverlay/removeOverlay ya existentes) — así el compositor sigue viendo una
//única lista de frames. La lista `_active` interna permite iterar/limpiar los
//overlays sin scan del zOrder completo.
//
//Threading: como todo el resto del server, los métodos se llaman bajo
//g_stateMutex (dispatch/reader thread). Los métodos NO re-lockean.
class OverlayManager {
public:
    explicit OverlayManager(WindowManager *wm);
    ~OverlayManager();

    //Muestra `o` en la posición indicada. Toma ownership: el manager delete
    //el overlay cuando se llama hide() o cuando se destruye el manager.
    //Retorna el mismo puntero para chaining (auxlia sitios como MainToolBar).
    Overlay *show(Overlay *o, Grect rect);

    //Oculta y libera el overlay. Idempotente (silent no-op si `o` no está
    //registrado — permite llamar en cleanup paths sin chequear).
    void hide(Overlay *o);

    //Reposiciona un overlay ya visible. Fuera de scope todavía, pero definido
    //en la interfaz para clarificar intención de diseño (usable por tooltips
    //que siguen al cursor).
    void reposition(Overlay *o, Grect rect);

    //Topmost-first — retorna el overlay activo más arriba que contenga `pos`
    //(en screen coords). Null si ninguno. Usado por dispatchMouse para rutear
    //clicks a overlays interactivos.
    Overlay *hitTest(Gpoint pos);

    //Cierra todos los overlays con isModal()=true. Usado por dispatchMouse al
    //detectar click fuera de cualquier overlay.
    void dismissAllModal();

private:
    WindowManager *_wm;
    Clist<Overlay *> *_active;
};

#endif
