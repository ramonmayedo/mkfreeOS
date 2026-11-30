#ifndef COMPOSER_H
#define COMPOSER_H
#include <basics/grect.h>
#include <graphics.h>
#include "../Services/windows/Window.h"
#include "../Services/interface/ICompositorSink.h"
#include "../Services/interface/IWindowStack.h"
#include "../Services/interface/IVideoOutput.h"
#include <basics/damageregion.h>
#include <basics/list.h>
#include "RenderFrame.h"

class DecorationRenderer;
class IDecorationTheme;
class ICursorTheme;
class WindowComposer;
class MenuComposer;
class DesktopComposer;
class CursorComposer;
class OverlayComposer;
class WindowEventBus;
class IInputContext;
class ICursorManager;
class ISynchronization;
class IFrameHook;

//Coordinador de composicion. Owna las capas concretas (WindowComposer,
//CursorComposer, MenuComposer, DesktopComposer) y les despacha por frameType.
//
//present() tiene dos fases:
//  buildFrame() — bajo g_stateMutex: snapshot del estado visual completo
//                 (damage, cursor, windows con sus surfaces).
//  render()     — fuera del lock: blit de pixels al back buffer.
//
//Esto permite que EventDispatcher procese eventos durante el blit (hasta
//~16ms por frame), eliminando la congestion del modelo anterior donde
//composeRegion() corria bajo lock.
class Composer : public ICompositorSink {
public:
    Composer(IWindowStack* stack, IVideoOutput* video,
              IDecorationTheme* decoTheme, ICursorTheme* cursorTheme,
              ISynchronization* sync);
    ~Composer();

    //DecorationRenderer vive dentro del WindowComposer — este getter
    //delega para compat con callers externos (window.cpp / windowservice.cpp).
    DecorationRenderer* decoration();
    //Getters de la capa cursor para los engancharse externos:
    //  input()  → EventServer (recibe eventos del mouse thread)
    //  cursor() → WindowManager (setCursor via ICursorManager)
    IInputContext*  input();
    ICursorManager* cursor();

    void changeResolution(int width, int height);

    //ICompositorSink — acumula damage. present() compone y envia.
    void invalidateWindow(Frame* frame) override;
    void invalidateRegion(Grect rect)    override;
    void invalidateAbove(Grect rect)     override;
    void drawRectDirty(Frame *frame, Grect rect);

    //Aliases de compat — delegan en pushDamage. drawWindow deja de ser inline
    //para poder publicar WindowInvalidated al bus (iter 3, live refresh).
    void drawWindow(Frame* frame);
    void drawRectIntersect(Grect& rect)    { pushDamage(rect); }
    void drawWindowsTop(Grect& rect)       { pushDamage(rect); }

    //Bus de eventos de ventana (NOT owned). Wireado desde WindowSubsystem
    //tras construir bus + composer. Si null, no se publica (útil en tests).
    void setEventBus(WindowEventBus* bus) { _bus = bus; }

    //Coalescing de resize interactivo. requestResize sobrescribe si hay pending.
    //Todos corren bajo g_stateMutex (garantizado por callers) excepto present().
    void requestResize(Window* w, Grect rect);
    void commitResize(Window* w);
    //Limpia el pending de w antes de hacer delete — llamado desde destroyWindow.
    void cancelResize(Window* w);

    //Coalescing de damage durante window MOVE (drag interactivo). En vez de
    //empujar oldRect + newRect por cada mouse event (hasta 5-10 pares por
    //tick de renderThread), acumula solo el oldRect ORIGINAL del inicio del
    //drag; el drawRect final se lee en buildFrame's flush. Los rects intermedios
    //se descartan — son innecesarios (bbox merged es identico).
    void requestDragDamage(Frame* w, Grect oldRect);

    //Hook genérico invocado por buildFrame ANTES del snapshot (bajo
    //g_stateMutex, único momento seguro sin render en curso). Owner
    //externo — Composer no conoce lo que hace el hook ni entidades
    //del scene graph.
    void setFrameHook(IFrameHook* h) { _frameHook = h; }

    //Ciclo de vida de surfaces de deco — delegados a WindowComposer.
    void createDecoSurface(int wid, int w, int h);
    void releaseWindowDecoRef(int wid);
    void resizeDecoSurface(int wid, int w, int h);
    //Fija el ancho de todas las deco surfaces (delegado). Llamar tras conocer
    //maximizedRect en WindowServer y antes de que se cree la primera ventana.
    void setMaxDecoWidth(int w);

    void present();

private:
    IWindowStack* _stack;
    SvideoArea    areaScreen;
    int*          buffer;
    Grect         screen;
    IVideoOutput* _video;

    DamageRegion  _damage;

    void pushDamage(Grect rect);

    struct PendingWindowChange {
        Window* window;
        Grect    rect;
    };
    Clist<PendingWindowChange*> _pendingChanges;
    PendingWindowChange* findPendingChange(Window* w);
    void applyPendingChanges();

    //Estado del drag pendiente — set por requestDragDamage, flusheado al
    //inicio de buildFrame como 2 pushDamage (originalOld + currentDrawRect).
    Frame* _pendingDragFrame;    //non-owning; nullptr si no hay drag pendiente
    Grect  _pendingDragOldRect;  //capturado en el primer evento del drag

    IFrameHook* _frameHook;   //non-owning; wired externally via setFrameHook

    WindowComposer*  _windowLayer;
    MenuComposer*    _menuLayer;
    DesktopComposer* _desktopLayer;
    CursorComposer*  _cursorLayer;
    OverlayComposer* _overlayLayer;
    Grect            _lastCursorRect;

    //Fases de present(). buildFrame corre bajo g_stateMutex; render fuera.
    void buildFrame(RenderFrame& out);
    void render(const RenderFrame& frame);

    //fastCopy directo (sin blend/deco) para tipos sin composer dedicado.
    //Hoy usado por ftToolBar (mainToolBar) — antes vivía inline en la rama
    //default de render().
    void composeBitmap(const RenderWindow& rw, const Grect& damageRect);

    //Publica WindowInvalidated en el bus si `f` es una Window. Llamado desde
    //los 3 entry points de damage per-frame (invalidateWindow, drawWindow,
    //drawRectDirty). Suscriptores (MainToolBar hover preview) refrescan
    //derivados. Guard: sólo publica si f->isWindow() — corta loops con overlays.
    void _notifyFrameDamaged(Frame* f);

    WindowEventBus*  _bus;   //NOT owned
};

#endif
