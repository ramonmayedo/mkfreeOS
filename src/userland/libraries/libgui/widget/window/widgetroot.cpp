#include "widgetroot.h"
#include "iwidgethost.h"
#include "../core/theme.h"
#include "../basics/canvasPainter.h"
#include "../basics/gcolor.h"
#include <Services/WindowServer.h>   //eCommandServer (csWake, ...)
#include <mkfreewire.h>                    //eEventKind (EVENT_CLICK_*, ...)
#include <input.h>                        //KEY_F8..F11, MOD_CTRL para debug shortcuts
#include <stdio.h>                        //printf para dumpTree
#include <conio.h>                        //klog para logDamage (Ctrl+F12)

WidgetRoot::WidgetRoot(IWidgetHost* host)
    : GWidget(0, 0, host->hostRect().width(), host->hostRect().height()),
      _host(host),
      _capturedWidget(0),
      _hoverWidget(0),
      _theme(0),
      _dirtyMutex(PTHREAD_MUTEX_INITIALIZER) {}
//_focus se auto-inicializa (ctor default de FocusManager pone _focused=0).
//_theme==0 → theme() cae en Theme::defaultTheme.
//_dirtyMutex arranca en sentinel LAZY — primer lock inicializa en el kernel.

const Theme& WidgetRoot::theme() const {
    return _theme ? *_theme : Theme::defaultTheme();
}

WidgetRoot::~WidgetRoot() {
    //Idempotente si nunca se locko (sentinel -1 lo trata como destroy no-op
    //en la impl de mkfreeOS libc).
    pthread_mutex_destroy(&_dirtyMutex);
}

void WidgetRoot::invalidate(const Grect& localRect) {
    //Aqui muere el bubble desde los widgets hijos. Acumular en _dirty
    //(clip al area cliente para descartar rects espurios). El envio al
    //server se difiere hasta el commit del proximo repaintDirty() — asi
    //multiples invalidates dentro de un mismo tick coalesce en un solo
    //frame + minimizan mensajes csInvalidateRect al windowserver.
    Grect clipped = localRect & Grect(0, 0, bounds().width(), bounds().height());
    if (clipped.isEmpty()) return;
    if (_debug.logDamage) {
        klog("inv.x", clipped.x());
        klog("inv.y", clipped.y());
        klog("inv.w", clipped.width());
        klog("inv.h", clipped.height());
    }
    pthread_mutex_lock(&_dirtyMutex);
    _dirty.add(clipped);
    pthread_mutex_unlock(&_dirtyMutex);
}

void WidgetRoot::wake() {
    //Fin del bubble para wake(): delega en el host (CWindowHost env csWake).
    if (_host) _host->wake();
}

void WidgetRoot::setClipboardText(const char* text, int len) {
    if (_host) _host->setClipboardText(text, len);
}

int WidgetRoot::getClipboardText(char* outBuf, int maxLen) {
    return _host ? _host->getClipboardText(outBuf, maxLen) : 0;
}

bool WidgetRoot::dispatchPaint(PaintContext& ctx) {
    if (!visible()) return false;
    //Fill del area cliente ACOTADO al damage. El pushClip del canvas ya
    //impide bleed a otras zonas; acotar aca ademas evita tocar pixels
    //que no forman parte del rect a repintar. Sin este fill el surface
    //quedaria con basura del allocator en el primer frame.
    //Coord system: al root nadie le hace pushOffset — el canvas esta
    //en su origen nativo. bounds() del root == hostRect (0,0,W,H).
    Grect clientArea(0, 0, bounds().width(), bounds().height());
    Grect fillRect = ctx.damage & clientArea;
    if (!fillRect.isEmpty())
        ctx.canvas->drawRect(fillRect, ctx.theme->windowBackground);
    paintChildren(ctx);
    return true;
}

void WidgetRoot::repaint() {
    //Full-frame: forzar damage completo y delegar en repaintDirty. El
    //sync de bounds (init + resize) sucede alli.
    markAllDirty();
    repaintDirty();
}

bool WidgetRoot::hasDirty() const {
    pthread_mutex_lock(&_dirtyMutex);
    bool has = !_dirty.empty();
    pthread_mutex_unlock(&_dirtyMutex);
    return has;
}

void WidgetRoot::markAllDirty() {
    Grect hr = _host->hostRect();
    pthread_mutex_lock(&_dirtyMutex);
    _dirty.collapseTo(hr);
    pthread_mutex_unlock(&_dirtyMutex);
}

void WidgetRoot::invalidateAll() {
    markAllDirty();
    //Despierta el main loop por si venimos de otro thread (worker/timer).
    //En el main thread es un round-trip vacio inocuo.
    wake();
}

void WidgetRoot::repaintDirty() {
    //Sync bounds con la surface actual — cubre 2 casos:
    //  1. Init: el WidgetRoot ctor corrio ANTES de attach() (init order
    //     de GWindowWidget: window→host→root), asi que hostRect era 0x0
    //     y bounds quedo stale.
    //  2. Resize server-side: cambia el size del surface — relayout auto
    //     via setBounds→doLayout.
    //setBounds es no-op si el size no cambio (guard interno + este if).
    Grect hr = _host->hostRect();
    if (!(bounds() == hr)) {
        setBounds(hr);
        //Rects acumulados pueden estar fuera del nuevo hostRect. Colapsar
        //a full para no perder pixels tras un resize brusco.
        pthread_mutex_lock(&_dirtyMutex);
        _dirty.collapseTo(hr);
        pthread_mutex_unlock(&_dirtyMutex);
    }

    //Swap-and-clear: mover rects a un DamageRegion local bajo lock, procesar
    //fuera del lock. Otros threads pueden llamar invalidate() sin bloquear
    //durante el paint. Nota: los rects nuevos acumulados durante el paint
    //quedan para el proximo frame — evita starvation del painter.
    DamageRegion pending;
    pthread_mutex_lock(&_dirtyMutex);
    _dirty.swap(pending);
    pthread_mutex_unlock(&_dirtyMutex);

    if (pending.empty()) return;

    GcanvasPainter* canvas = _host->acquireCanvas();
    if (!canvas) return;
    PaintContext ctx;
    ctx.canvas = canvas;
    ctx.theme  = &theme();

    //Heuristica bbox-vs-multi. Si son pocos rects grandes o cubren >60%
    //del hostRect, un solo pass con el bounding box es mas barato que N
    //recorridos del arbol de widgets (cada recorrido paga: setup del
    //PaintContext + intersect por child + pushClip/popClip). Umbral:
    //count > 4 rects, o cobertura del bbox > 60% del area total.
    Grect bbox       = pending.boundingBox();
    int   hostArea   = hr.width() * hr.height();
    int   bboxArea   = bbox.width() * bbox.height();
    int   totalDirty = pending.totalArea();
    bool  useBbox    = (pending.count() > 4)
                    || (hostArea > 0
                        && bboxArea * 10 > hostArea * 6
                        && totalDirty * 20 >= bboxArea * 19);

    if (_debug.logDamage) {
        klog("rp.cnt",  pending.count());
        klog("rp.bbox", useBbox ? 1 : 0);
        for (int i = 0; i < pending.count(); i++) {
            Grect r = pending.get(i);
            klog("r.x", r.x());
            klog("r.y", r.y());
            klog("r.w", r.width());
            klog("r.h", r.height());
        }
    }

    //Limpiar bordes del frame anterior: repintar sin overlay para que no
    //queden acumulados en el framebuffer.
    if (_debug.showDamage && !_debugOverlayRects.empty()) {
        for (int i = 0; i < _debugOverlayRects.count(); i++) {
            Grect r = _debugOverlayRects.get(i);
            canvas->pushClip(r);
            ctx.damage = r;
            dispatchPaint(ctx);
            canvas->popClip();
            _host->invalidateHost(r);
        }
        _debugOverlayRects.clear();
    }

    if (useBbox) {
        canvas->pushClip(bbox);
        ctx.damage = bbox;
        dispatchPaint(ctx);
        drawDebugOverlays(canvas, bbox);
        canvas->popClip();
        _host->invalidateHost(bbox);
    } else {
        for (int i = 0; i < pending.count(); i++) {
            Grect r = pending.get(i);
            canvas->pushClip(r);
            ctx.damage = r;
            dispatchPaint(ctx);
            drawDebugOverlays(canvas, r);
            canvas->popClip();
            _host->invalidateHost(r);
        }
    }

    //Registrar los rects que acaban de recibir borde para limpiarlos
    //en el proximo frame.
    if (_debug.showDamage) {
        _debugOverlayRects.clear();
        if (useBbox) {
            _debugOverlayRects.add(bbox);
        } else {
            for (int i = 0; i < pending.count(); i++)
                _debugOverlayRects.add(pending.get(i));
        }
    }

    _host->releaseCanvas(canvas);
    _host->present();
}

Gpoint WidgetRoot::rootToLocal(IWidget* target, int rx, int ry) const {
    //target.bounds() esta en coords de su parent. Sumamos offsets del
    //target hacia arriba hasta el root para obtener el origen global del
    //target, y despues restamos ese origen al punto para obtener locales.
    Gpoint origin(0, 0);
    const IWidget* w = target;
    while (w) {
        Grect b = w->bounds();
        origin = Gpoint(origin.x() + b.x(), origin.y() + b.y());
        w = w->parent();
    }
    return Gpoint(rx - origin.x(), ry - origin.y());
}

void WidgetRoot::dispatchInput(int cmd, int p1, int p2) {
    //cmd es un eEventKind (EVENT_*). recvServerMsg desempaqueta esEvent y
    //retorna kind como cmd.
    switch (cmd) {
        case EVENT_CLICK_DOWN: {
            //Hit-test aqui centraliza el routing: MouseDown fija el
            //captured widget, todos los eventos subsecuentes van ahi
            //(hasta el MouseUp que rompe la captura).
            IWidget* target = hitTest(p1, p2);
            _capturedWidget = target;
            if (target) {
                Gpoint l = rootToLocal(target, p1, p2);
                target->dispatchMouse(kWiMouseDown, l.x(), l.y());
            }
            break;
        }
        case EVENT_MOUSE_MOVE: {
            if (_capturedWidget) {
                //Durante captura (drag): dispatch directo sin hitTest — el resultado
                //seria ignorado de todas formas (hover no se actualiza en captura).
                Gpoint l = rootToLocal(_capturedWidget, p1, p2);
                _capturedWidget->dispatchMouse(kWiMouseMove, l.x(), l.y());
            } else {
                IWidget* newHover = hitTest(p1, p2);
                if (newHover) {
                    Gpoint l = rootToLocal(newHover, p1, p2);
                    newHover->dispatchMouse(kWiMouseMove, l.x(), l.y());
                }
                if (newHover != _hoverWidget) {
                    if (_hoverWidget) _hoverWidget->dispatchMouse(kWiMouseLeave, 0, 0);
                    if (newHover)     newHover->dispatchMouse(kWiMouseEnter, 0, 0);
                    _hoverWidget = newHover;
                }
            }
            break;
        }
        case EVENT_CLICK_UP: {
            IWidget* target = _capturedWidget ? _capturedWidget : hitTest(p1, p2);
            _capturedWidget = 0;
            if (target) {
                Gpoint l = rootToLocal(target, p1, p2);
                target->dispatchMouse(kWiMouseUp, l.x(), l.y());
            }
            //Re-evaluar hover tras soltar la captura
            IWidget* newHover = hitTest(p1, p2);
            if (newHover != _hoverWidget) {
                if (_hoverWidget) _hoverWidget->dispatchMouse(kWiMouseLeave, 0, 0);
                if (newHover)     newHover->dispatchMouse(kWiMouseEnter, 0, 0);
                _hoverWidget = newHover;
            }
            break;
        }
        case EVENT_KEY_DOWN:
        case EVENT_KEY_UP: {
            //Teclado siempre al foco. Si nadie tiene foco, va al root.
            //Wire: p1 = codepoint (char32_t), p2 = (keycode<<16) | (mods&0xFFFF).
            //Usamos dispatchKeyEvent que expone los 3 campos al widget; el
            //default de GWidget cae al onKeyDown(codepoint) legacy si el
            //widget no implementa onKeyEvent.
            unsigned int codepoint = (unsigned int) p1;
            unsigned int keycode   = ((unsigned int) p2) >> 16;
            unsigned int modifiers = ((unsigned int) p2) & 0xFFFF;
            //Debug shortcuts (Ctrl+F8..F12). Interceptados aca ANTES del focus
            //routing — no propagan al widget con foco. Solo en EVENT_KEY_DOWN
            //para no doblar la accion en el release.
            if (cmd == EVENT_KEY_DOWN && (modifiers & MOD_CTRL)) {
                bool handled = true;
                switch (keycode) {
                    case KEY_F8:  _debug.flashRepaint = !_debug.flashRepaint;
                                  markAllDirty(); break;
                    case KEY_F9:  dumpTree();                                  break;
                    case KEY_F10: _debug.showBounds   = !_debug.showBounds;
                                  markAllDirty(); break;
                    case KEY_F11: _debug.showDamage   = !_debug.showDamage;
                                  markAllDirty(); break;
                    case KEY_F12: _debug.logDamage    = !_debug.logDamage;
                                  klog("logDmg", _debug.logDamage ? 1 : 0); break;
                    default:      handled = false;
                }
                if (handled) return;
            }
            IWidget* target = _focus.focused();
            if (!target) target = this;
            int which = (cmd == EVENT_KEY_DOWN) ? kWiKeyDown : kWiKeyUp;
            target->dispatchKeyEvent(which, keycode, modifiers, codepoint);
            break;
        }
        case EVENT_MOUSE_WHEEL: {
            //La rueda va al widget bajo el cursor (_hoverWidget actualizado por EVENT_MOUSE_MOVE).
            IWidget* target = _hoverWidget;
            if (target)
                target->dispatchMouse(kWiMouseWheel, -p1, 0);
            break;
        }
        //EVENT_WAKE: no-op explicito — su unica funcion es haber desbloqueado
        //el recv del main loop. El repaint() que corre despues del dispatch
        //en gwindowwidget.cpp es lo que hace visible el cambio de estado.
        case EVENT_WAKE: break;
        //Otros (EVENT_TIMER, EVENT_RESIZE_REQUEST): fuera de scope aca — el caller
        //los maneja antes de llamar dispatchInput.
        default: break;
    }
}

//setFocus / focusedWidget viven inline en widgetroot.h — delegan a _focus.
//La logica real (guard canFocus, dedupe, futuro onFocus/onBlur dispatch)
//esta en FocusManager::setFocus.

//========= Debug overlays / dumpTree ==========================================

static Gcolor debugRandomColor() {
    //LFSR simple. Suficiente para distinguir frames — la calidad de
    //aleatoriedad no importa, solo la variacion perceptible por el ojo.
    static unsigned int seed = 0xdeadbeef;
    seed = seed * 1103515245u + 12345u;
    unsigned char r = (unsigned char)((seed >> 16) & 0xff);
    unsigned char g = (unsigned char)((seed >> 8)  & 0xff);
    unsigned char b = (unsigned char)( seed        & 0xff);
    return Gcolor(r, g, b);
}

//Dibuja SOLO el borde 1-pixel de `r` sin tapar el interior. drawRectBorder
//del canvas rellena el interior con colorRect — para overlays no queremos
//eso. Usamos 4 drawRect de 1 pixel — bordes que no ocluyen el contenido.
static void drawBorderOnly(GcanvasPainter* c, const Grect& r, Gcolor col) {
    int w = r.width(), h = r.height();
    if (w <= 0 || h <= 0) return;
    int x = r.x(), y = r.y();
    c->drawRect(Grect(x,         y,           w, 1), col);   //top
    c->drawRect(Grect(x,         y + h - 1,   w, 1), col);   //bottom
    c->drawRect(Grect(x,         y,           1, h), col);   //left
    c->drawRect(Grect(x + w - 1, y,           1, h), col);   //right
}

void WidgetRoot::drawBoundsOverlay(GcanvasPainter* c, IWidget* w, int ox, int oy) {
    //Recursivo en coords absolutas del root. Cyan (0,200,200). Skip si
    //el widget no intersecta el clip actual — evita trabajo fuera del damage.
    Grect b = w->bounds();
    Grect abs(ox + b.x(), oy + b.y(), b.width(), b.height());
    if (!abs.intersects(c->cutRect)) return;
    drawBorderOnly(c, abs, Gcolor((unsigned char)0,
                                  (unsigned char)200,
                                  (unsigned char)200));
    const Clist<IWidget*>& kids = w->children();
    for (Cnode<IWidget*>* n = kids.headNode(); n; n = n->getNext())
        drawBoundsOverlay(c, n->getData(), abs.x(), abs.y());
}

void WidgetRoot::drawDebugOverlays(GcanvasPainter* c, const Grect& damageRect) {
    //Orden: flash (tinte de fondo) → bounds (encima) → damage (borde exterior).
    //Todos dibujan dentro del pushClip del caller — no leak fuera del damage.
    if (_debug.flashRepaint) {
        //Rellena todo el rect con color aleatorio del frame. Efecto "paint
        //flashing" tipo Chrome DevTools: zona que se repinta parpadea con
        //colores distintos frame a frame.
        c->drawRect(damageRect, debugRandomColor());
    }
    if (_debug.showBounds) {
        //Recorre todo el arbol pintando bordes cyan. El clip (pushClip del
        //caller) limita a la zona danada; el early-exit por intersects
        //adentro salta subramas fuera del damage.
        drawBoundsOverlay(c, this, 0, 0);
    }
    if (_debug.showDamage) {
        //Borde magenta del rect danado. Se ve claro cuales rects se envian.
        drawBorderOnly(c, damageRect, Gcolor((unsigned char)255,
                                             (unsigned char)0,
                                             (unsigned char)255));
    }
}

static void dumpTreeRecursive(const IWidget* w, int depth) {
    for (int i = 0; i < depth; i++) printf("  ");
    Grect b = w->bounds();
    printf("Widget bounds=(%d,%d,%d,%d) paints=%u\n",
           b.x(), b.y(), b.width(), b.height(), w->paintCount());
    const Clist<IWidget*>& kids = w->children();
    for (Cnode<IWidget*>* n = kids.headNode(); n; n = n->getNext())
        dumpTreeRecursive(n->getData(), depth + 1);
}

void WidgetRoot::dumpTree() const {
    printf("=== WidgetRoot::dumpTree ===\n");
    dumpTreeRecursive(this, 0);
    printf("=============================\n");
}
