#include "Composer.h"
#include <mkfreewire.h>   //ShmWindowHeader — protocolo SWAP doble slot
#include "IFrameHook.h"
#include "WindowComposer.h"
#include "MenuComposer.h"
#include "DesktopComposer.h"
#include "CursorComposer.h"
#include "OverlayComposer.h"
#include "BitmapBlitter.h"
#include "../Services/themes/IDecorationTheme.h"
#include "../Services/themes/ICursorTheme.h"
#include "../Services/WindowServer.h"    //extern IMutex* g_stateMutex
#include "../Services/windows/WindowEventBus.h"
#include <stdio.h>

Composer::Composer(IWindowStack* stack, IVideoOutput* video,
                     IDecorationTheme* decoTheme, ICursorTheme* cursorTheme,
                     ISynchronization* sync) {
    _stack = stack;
    _video = video;
    buffer = 0;
    _lastCursorRect = Grect(0, 0, 0, 0);
    _windowLayer  = new WindowComposer(decoTheme, sync);
    _menuLayer    = new MenuComposer();
    _desktopLayer = new DesktopComposer();
    _cursorLayer  = new CursorComposer(cursorTheme);
    _overlayLayer = new OverlayComposer();
    _bus          = 0;   //wireado post-ctor via setEventBus
    _frameHook    = 0;   //wireado post-ctor via setFrameHook
    _pendingDragFrame = 0;
}

Composer::~Composer() {
    if (buffer) delete[] buffer;
    while (_pendingChanges.count()) {
        PendingWindowChange* p = _pendingChanges.removeFirst();
        delete p;
    }
    if (_windowLayer)  delete _windowLayer;
    if (_menuLayer)    delete _menuLayer;
    if (_desktopLayer) delete _desktopLayer;
    if (_cursorLayer)  delete _cursorLayer;
    if (_overlayLayer) delete _overlayLayer;
}

//----- Getters de layers -------------------------------------------------------

DecorationRenderer* Composer::decoration() { return _windowLayer->decoration(); }
IInputContext*      Composer::input()      { return _cursorLayer; }
ICursorManager*     Composer::cursor()     { return _cursorLayer; }

//----- Pending window changes (resize coalescing) ------------------------------

Composer::PendingWindowChange* Composer::findPendingChange(Window* w) {
    for (Cnode<PendingWindowChange*>* n = _pendingChanges.headNode(); n; n = n->getNext()) {
        PendingWindowChange* p = n->getData();
        if (p->window == w) return p;
    }
    return 0;
}

void Composer::requestResize(Window* w, Grect rect) {
    PendingWindowChange* p = findPendingChange(w);
    if (p) { p->rect = rect; return; }
    p = new PendingWindowChange;
    p->window = w;
    p->rect   = rect;
    _pendingChanges.add(p);
}

void Composer::commitResize(Window* w) {
    PendingWindowChange* p = findPendingChange(w);
    if (!p) return;
    Grect r = p->rect;
    _pendingChanges.remove(p);
    delete p;
    w->resizeWindow(r);
}

void Composer::cancelResize(Window* w) {
    PendingWindowChange* p = findPendingChange(w);
    if (p) { _pendingChanges.remove(p); delete p; }
    //Si el window esta pendiente de flush por drag y se cierra ahora, evitamos
    //derreferenciar el Frame* muerto en el proximo buildFrame.
    if (_pendingDragFrame == (Frame*) w) _pendingDragFrame = 0;
}

//Coalescing de damage durante drag. Ver comentario en Composer.h. Corre bajo
//g_stateMutex (via Window::changePosition dentro de dispatchMouse).
void Composer::requestDragDamage(Frame* w, Grect oldRect) {
    if (_pendingDragFrame == 0) {
        _pendingDragFrame   = w;
        _pendingDragOldRect = oldRect;
    } else if (_pendingDragFrame == w) {
        //Mismo window continuando el drag: preservar el oldRect ORIGINAL,
        //ignorar los intermedios. drawRect final se lee en buildFrame.
    } else {
        //Otro window arranco su drag mientras uno estaba pendiente: flushear
        //el previo antes de aceptar el nuevo. Preserva el damage acumulado.
        //Bounding box (old | new) para evitar gap entre rects disjuntos.
        pushDamage(_pendingDragOldRect | _pendingDragFrame->drawRect);
        _pendingDragFrame   = w;
        _pendingDragOldRect = oldRect;
    }
}

void Composer::applyPendingChanges() {
    while (_pendingChanges.count()) {
        PendingWindowChange* p = _pendingChanges.removeFirst();
        p->window->resizeWindow(p->rect);
        delete p;
    }
}

//----- Deco surface lifecycle (delegados a WindowComposer) --------------------

void Composer::createDecoSurface(int wid, int w, int h) {
    _windowLayer->createDecoSurface(wid, w, h);
}

void Composer::releaseWindowDecoRef(int wid) {
    _windowLayer->releaseWindowDecoRef(wid);
}

void Composer::resizeDecoSurface(int wid, int w, int h) {
    _windowLayer->resizeDecoSurface(wid, w, h);
}

void Composer::setMaxDecoWidth(int w) {
    _windowLayer->setMaxDecoWidth(w);
}

//----- Damage plumbing --------------------------------------------------------

void Composer::pushDamage(Grect rect) {
    if (!rect.intersects(screen)) return;
    rect &= screen;
    _damage.add(rect);
    if (_damage.count() >= DamageRegion::MAX_RECTS)
        _damage.collapseTo(screen);
}

void Composer::invalidateWindow(Frame* f) {
    pushDamage(f->drawRect);
    _notifyFrameDamaged(f);
}
void Composer::invalidateRegion(Grect r) { pushDamage(r); }
void Composer::invalidateAbove(Grect r)  { pushDamage(r); }

void Composer::drawWindow(Frame* frame) {
    pushDamage(frame->drawRect);
    _notifyFrameDamaged(frame);
}

void Composer::drawRectDirty(Frame* frame, Grect rectLocal) {
    Grect screenRect(frame->drawRect.left() + rectLocal.left(),
                     frame->drawRect.top()  + rectLocal.top(),
                     rectLocal.width(), rectLocal.height());
    pushDamage(screenRect);
    _notifyFrameDamaged(frame);
}

void Composer::_notifyFrameDamaged(Frame* f) {
    if (!_bus || !f || !f->isWindow()) return;
    WindowEvent ev = { WindowInvalidated, f->id() };
    _bus->publish(ev);
}

//----- Resolucion -------------------------------------------------------------

void Composer::changeResolution(int width, int height) {
    if (buffer) delete[] buffer;
    //Buffer alloca EXACTO w*h (antes tenia (w+1)*(h+1) — guarda defensiva sin
    //razon documentada, sospechoso de tapar off-by-one en el pipeline).
    buffer = new int[width * height];
    _video->setMode(width, height, 32);
    screen = Grect(0, 0, width, height);
    areaScreen.area = buffer;
    areaScreen.trueLeft = 0;
    areaScreen.trueTop = 0;
    areaScreen.trueWidth = width;
    areaScreen.width = width;
    areaScreen.height = height;
    areaScreen.trueHeight = height;
    _cursorLayer->setBounds(width, height);
    _damage.collapseTo(screen);
}

//----- Composicion + present --------------------------------------------------

//Bajo g_stateMutex: snapshot del estado visual completo.
//Repinta la deco de ventanas sucias, adquiere refs a las surfaces, copia
//el damage y el estado del cursor. render() consume el frame fuera del lock.
void Composer::buildFrame(RenderFrame& out) {
    //Hook externo (WindowService) — aplica csResizeCommit encolados
    //ANTES del snapshot, bajo g_stateMutex. Único momento seguro:
    //render anterior ya terminó (~RenderFrame corrió) y el próximo
    //aún no empezó. Composer no conoce lo que hace el hook.
    if (_frameHook) _frameHook->onBeforeBuildFrame();
    applyPendingChanges();

    //Flush del drag damage pendiente: durante un drag interactivo, cada
    //mouse event solo actualiza _pendingDragOldRect (primera vez) / drawRect
    //(cada vez). Aqui empujamos el par (originalOld, currentDrawRect) UNA
    //vez por frame — los N-1 pushes intermedios de mouse events se ahorraron.
    if (_pendingDragFrame) {
        //FIX raya: bounding box (old | new) en vez de 2 pushes separados.
        //Evita gap si drag rápido cross-frame.
        pushDamage(_pendingDragOldRect | _pendingDragFrame->drawRect);
        _pendingDragFrame = 0;
    }

    out.cursor = _cursorLayer->snapshot();

    pushDamage(_lastCursorRect);
    pushDamage(out.cursor.rect);
    _lastCursorRect = out.cursor.rect;
    out.damage.swap(_damage);

    out.windowCount = 0;
    int n = _stack->count();
    if (n > RenderFrame::MAX_WINDOWS) n = RenderFrame::MAX_WINDOWS;
    for (int i = 0; i < n; i++) {
        Frame* f        = _stack->getFrame(i);
        RenderWindow& rw = out.windows[out.windowCount++];
        rw.type          = f->frameType;
        rw.drawRect      = f->drawRect;
        //Protocolo SWAP: si el frame tiene SHM con doble slot, leer hdr->front
        //dinamicamente para seleccionar el slot activo. Corremos bajo g_stateMutex
        //— el flip de front (WINDOW_SWAP_BUFFER) tambien toma el mutex, sin race.
        if (f->frameType == ftWindow && f->shmBase()) {
            const ShmWindowHeader* hdr = (const ShmWindowHeader*) f->shmBase();
            int front = hdr->front;
            rw.contentPixels = (const int*)
                (f->shmBase() + sizeof(ShmWindowHeader) + front * hdr->slotBytes);
        } else {
            rw.contentPixels = (const int*) f->painter->canvas->data();
        }
        rw.contentStride = f->frameRect.width();
        rw.decoration    = 0;
        rw.renderMode    = wrOpaque;
        rw.opacity       = 255;
        rw.shape         = 0;
        if (f->frameType == ftWindow) {
            Window* w        = (Window*) f;
            RenderSurface* ds = _windowLayer->getDecoSurface(w->wid);
            if (ds) {
                //Repaint diferido: los setters solo marcan dirty; aqui pintamos
                //si hace falta, una vez por window por frame, bajo lock.
                if (w->decoDirty()) {
                    _windowLayer->decoration()->paint(ds->painter(), w);
                    w->clearDecoDirty();
                }
                ds->acquire();       //RenderFrame toma su ref
                rw.decoration = ds;  //~RenderWindow la libera al terminar render
            }
            rw.renderMode = w->renderMode();
            rw.opacity    = w->opacity();
            rw.shape      = w->activeShape();
        } else {
            //Overlays y otros frames no-Window: leen opacity via el virtual
            //(Frame default = 255 = opaco; Overlay override devuelve _opacity).
            int op = f->frameOpacity();
            if (op < 255) { rw.renderMode = wrAlpha; rw.opacity = op; }
        }
    }
}

//Fuera del lock: blit de pixels al back buffer iterando damage x windows.
//Sin acceso a Window* ni WindowManager.
void Composer::render(const RenderFrame& frame) {
    int destStride = screen.width();
    for (int i = 0; i < frame.damage.count(); i++) {
        Grect rect = frame.damage.get(i);
        for (int j = 0; j < frame.windowCount; j++) {
            const RenderWindow& rw = frame.windows[j];
            if (!rw.drawRect.intersects(rect)) continue;
            switch (rw.type) {
            case ftWindow:
                _windowLayer->composeWindow(rw, buffer, destStride, rect);
                break;
            case ftMenu:
                _menuLayer->composeMenu(rw, buffer, destStride, rect);
                break;
            case ftDesktop:
                _desktopLayer->composeDesktop(rw, buffer, destStride, rect);
                break;
            case ftOverlay:
                _overlayLayer->composeOverlay(rw, buffer, destStride, rect);
                break;
            default:
                composeBitmap(rw, rect);
                break;
            }
        }
        _cursorLayer->blend(buffer, destStride, rect, frame.cursor);
    }
}

void Composer::composeBitmap(const RenderWindow& rw, const Grect& damageRect) {
    Grect draw = rw.drawRect;
    draw &= damageRect;
    if (draw.isEmpty()) return;
    int* d = areaScreen.area + draw.left() + draw.top() * areaScreen.trueWidth;
    int* s = (int*) rw.contentPixels
             + (draw.y() - rw.drawRect.y()) * rw.contentStride
             + (draw.x() - rw.drawRect.x());
    BitmapBlitter::copy(s, d, draw.height(), draw.width(),
                        rw.contentStride, areaScreen.trueWidth);
}

void Composer::present() {
    //FASE 1 — bajo g_stateMutex: snapshot del estado visual.
    //La composicion pixel-a-pixel (render) ocurre fuera del lock, dejando
    //al EventDispatcher libre durante el blit (~16ms por frame a 60fps).
    RenderFrame frame;
    g_stateMutex->lock();
    buildFrame(frame);
    g_stateMutex->unlock();

    //FASE 2 — fuera del lock: blit al back buffer.
    render(frame);

    //FASE 3 — fuera del lock: volcar al hardware.
    for (int i = 0; i < frame.damage.count(); i++)
        _video->present(buffer, frame.damage.get(i), screen.width());

    //~RenderFrame() → ~RenderWindow() x N → decoration->release()
}
