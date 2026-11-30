#ifndef WIDGETROOT_H
#define WIDGETROOT_H
#include "../core/gwidget.h"
#include "../core/focusmanager.h"
#include "../basics/damageregion.h"
#include "../basics/debugflags.h"
#include <pthread.h>

class IWidgetHost;
class Theme;
class GcanvasPainter;

//Raiz del arbol de widgets. Un solo WidgetRoot por CWindow. Diferencias
//frente a un GWidget normal:
//  - conoce a IWidgetHost (donde bubbling de invalidate termina).
//  - owna un FocusManager (fuente de verdad del foco del arbol).
//  - expone repaint() y dispatchInput() como entry-points del client.
class WidgetRoot : public GWidget {
public:
    WidgetRoot(IWidgetHost* host);
    virtual ~WidgetRoot();

    //Override: corta el bubble del invalidate y lo empuja al host.
    void invalidate(const Grect& localRect) override;
    using GWidget::invalidate;   //hacer visible el override sin args

    //Override: delega en el host (env csWake al server para despertar recv).
    void wake() override;

    //Override: delega en el host (CClient::clipboardSetText/GetText).
    void setClipboardText(const char* text, int len) override;
    int  getClipboardText(char* outBuf, int maxLen) override;

    //Override: pinta el fondo del area cliente con theme->windowBackground
    //y despues los children. El server dibuja decoraciones (title bar +
    //bordes) — el widget tree owna el area cliente y su fondo.
    bool dispatchPaint(PaintContext& ctx) override;

    //Renderiza un frame COMPLETO. Ignora el damage acumulado y pinta
    //todo el hostRect. Uso limitado a `show()` inicial y fallback en
    //rutas que quieran forzar full-frame. Para el ciclo normal usar
    //`repaintDirty()` que respeta el DamageRegion acumulado.
    void repaint();

    //Renderiza sólo las regiones acumuladas via `invalidate()` (damage-
    //driven). Skipping automatico de widgets no afectados via el
    //intersect de `paintChildren`. Heuristico bbox-vs-multi para
    //balancear costo de N traversals contra pixels desperdiciados.
    //No-op si no hay damage. Llamado desde el event loop del cliente.
    void repaintDirty();

    //Consulta si hay damage pendiente — el event loop lo usa para
    //saltarse `repaintDirty()` en eventos que no cambian pixels.
    bool hasDirty() const;

    //Fuerza que el proximo frame sea completo (colapsa a hostRect).
    //Uso: `show()` inicial, resize server-side, cambio de theme global.
    void markAllDirty();

    //Marca todo dirty + despierta el main loop. Uso desde app cuando
    //quiere disparar un full-frame desde otro thread (cambio de theme
    //desde worker, reload de datos globales).
    void invalidateAll();

    //Entry-point para el event loop del client. cmd = kind del
    //wire (EVENT_CLICK_*/MOUSE_MOVE/KEY_*/WHEEL/WAKE). Coords en el
    //espacio del root (que == coords de la surface).
    void dispatchInput(int cmd, int p1, int p2);

    //Estado real del foco del arbol — delegado a FocusManager. Override
    //del default de GWidget que forward-ea al parent.
    IWidget* focusedWidget() const override { return _focus.focused(); }
    void     setFocus(IWidget* w) override { _focus.setFocus(w); }

    //Acceso al manager para APIs futuras (Tab navigation, focus history).
    FocusManager&       focus()       { return _focus; }
    const FocusManager& focus() const { return _focus; }

    //Tema activo. Ptr externo — NO owned; la app owna el Theme y
    //controla su lifetime (garantiza que vive mas que el root). Pasar
    //nullptr = volver al defaultTheme.
    void         setTheme(const Theme* t) { _theme = t; }
    //Retorna el theme efectivo: el asignado, o el default si nadie
    //asigno. Nunca null.
    const Theme& theme() const;

    //Debug flags para introspeccion visual (overlays de damage/bounds/flash).
    //Setter dispara markAllDirty para que el toggle sea inmediato. Getter
    //devuelve referencia const — la app puede leer estado actual.
    void                  setDebugFlags(const GGuiDebugFlags& f) {
        _debug = f;
        markAllDirty();
    }
    const GGuiDebugFlags& debugFlags() const { return _debug; }
    //Imprime recursivamente el arbol al stdout: indentacion por depth,
    //bounds + paintCount por widget. Uso: puntual via Ctrl+F9 o llamada
    //programatica desde la app para diagnostico.
    void                  dumpTree() const;

private:
    //Convierte coords en el espacio del root a locales de `target`.
    //Solo usa IWidget::parent() + IWidget::bounds() — interface-clean.
    Gpoint rootToLocal(IWidget* target, int rx, int ry) const;

    IWidgetHost* _host;
    FocusManager _focus;   //reemplaza el _focused suelto
    //Widget que capturo la interaccion tras el MouseDown. Todos los
    //MouseMove y el MouseUp subsecuente se rutean ahi, incluso si el
    //cursor sale de su bounds. Se limpia al recibir MouseUp.
    IWidget*     _capturedWidget;
    //Widget bajo el cursor en este momento. Se actualiza en EVENT_MOUSE_MOVE
    //cuando no hay captura activa; genera kWiMouseEnter/Leave al cambiar.
    IWidget*     _hoverWidget;
    //Theme externo (no owned). nullptr → theme() cae en defaultTheme.
    const Theme* _theme;

    //Damage acumulado desde el ultimo `repaintDirty()`. Poblado por
    //`invalidate()` (bubble desde widgets hijos). Consumido y limpiado
    //por `repaintDirty()` bajo lock.
    DamageRegion _dirty;
    //Serializa acceso a _dirty entre el main thread (repaintDirty) y
    //otros threads que puedan llamar invalidate() (timers pthread,
    //workers de la app). LAZY init: PTHREAD_MUTEX_INITIALIZER pone
    //_sem=-1 y el primer lock lo inicializa en el kernel.
    mutable pthread_mutex_t _dirtyMutex;

    //Flags de debug visual. Todos default false — cost=0 si no activados.
    //Toggle via setDebugFlags (API) o Ctrl+F8..F11 (interceptado en
    //dispatchInput antes del focus routing).
    GGuiDebugFlags _debug;
    //Rects que tuvieron borde de debug en el frame anterior (showDamage).
    //En el proximo repaintDirty se repintan sin borde para limpiar el borde stale.
    DamageRegion _debugOverlayRects;
    //Helpers privados para overlays (impl en widgetroot.cpp).
    void drawDebugOverlays(GcanvasPainter* c, const Grect& damageRect);
    void drawBoundsOverlay(GcanvasPainter* c, IWidget* w, int ox, int oy);
};

#endif
