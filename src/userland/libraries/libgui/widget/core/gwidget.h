#ifndef GWIDGET_H
#define GWIDGET_H
#include "iwidget.h"
#include "iwidgetdecorator.h"
#include "../basics/gpoint.h"

class GWidget;
class ILayoutManager;

//Callbacks app-facing. Separan "que hace internamente el widget"
//(virtuales onXxx) de "notificar a la app" (estos punteros). La app
//asigna; la base los dispara desde los handlers virtuales por defecto.
typedef void (WidgetCallback)(IWidget* sender);
typedef void (MouseCallback) (IWidget* sender, int x, int y);
typedef void (KeyCallback)   (IWidget* sender, int key);

//Impl base concreta. Todas las subclases (Panel, Label, Button, ...)
//heredan de aqui. Provee:
//  - geometria + tree management
//  - virtuales onXxx para comportamiento interno (override en subclase)
//  - callbacks publicos para notificar a la app
//  - dispatch* con hit-testing / bubbling / clipping
//
//OWNERSHIP: GWidget es DUENO de sus children Y de sus decoradores.
//addChild transfiere ownership; el dtor borra recursivamente. NUNCA hagas
//`delete childWidget` manualmente si esta en el arbol. Para quitarlo sin
//borrarlo usa removeChild (corta el vinculo; el caller se hace cargo).
//addDecorator transfiere ownership; el dtor borra los decoradores antes
//que los children. removeDecorator saca el puntero de la lista pero NO
//borra — util si el caller quiere reutilizar el decorador en otro widget.
//
//INTERFACE-CLEAN: el arbol acepta cualquier IWidget, no solo GWidget.
//addChild/removeChild/hitTest/mapToRoot solo usan la API de IWidget —
//sin static_cast. Puedes mezclar impls (mocks de test, decoradores,
//otra libreria) siempre que respeten el contrato.
class GWidget : public IWidget {
public:
    GWidget(int x, int y, int width, int height);
    //Borra recursivamente los children (ver bloque OWNERSHIP arriba).
    virtual ~GWidget();

    //IWidget — geometria
    Grect bounds()     const override { return _bounds; }
    Grect clientRect() const override { return _clientRect; }
    void  setBounds(const Grect& b) override;
    //Default: si hay layout, delega; sino retorna bounds actual. Leaf
    //widgets (Button, Label) overriden con su calculo (texto+padding).
    Gsize preferredSize() const override;
    //Default: 0 (fijo). Setter para asignar en construccion del layout.
    int   stretchFactor() const override { return _stretchFactor; }
    void  setStretchFactor(int s) { _stretchFactor = s; }

    //IWidget — arbol
    IWidget*                parent()   const override { return _parent; }
    //setParent: convencion documentada en IWidget — solo lo llama el
    //framework via addChild/removeChild. Usarlo directo desde app corrompe
    //la _children del parent viejo.
    void                    setParent(IWidget* p) override { _parent = p; }
    const Clist<IWidget*>&  children() const override { return _children; }
    void addChild   (IWidget* w) override;
    void removeChild(IWidget* w) override;

    //IWidget — estado
    bool visible()  const override { return _visible; }
    void setVisible(bool v) override;
    bool enabled()  const override { return _enabled; }
    void setEnabled(bool v) override;
    bool hasFocus() const override;   //compara con root->focusedWidget()
    //Default: forward al parent (solo WidgetRoot lo overriden con estado real).
    IWidget* focusedWidget() const override;
    //Default: pasivo (Panel, Label). Widgets interactivos overriden.
    bool canFocus() const override { return false; }

    //IWidget — invalidacion (bubblea al parent; root corta el bubble)
    void invalidate() override;
    void invalidate(const Grect& localRect) override;

    //IWidget — dispatch
    bool dispatchPaint(PaintContext& ctx)     override;
    bool dispatchMouse(int cmd, int x, int y) override;
    bool dispatchKey  (int cmd, int key)      override;
    bool dispatchKeyEvent(int cmd, unsigned int keycode,
                          unsigned int modifiers,
                          unsigned int codepoint) override;

    //Debug counter — incrementado por dispatchPaint. Consumido por
    //WidgetRoot::dumpTree. Cost: +4 B por widget, 1 inc por paint. Always-on.
    unsigned int paintCount() const override { return _paintCount; }

    //IWidget — hit-test polimorfico (default = rectangular por _bounds)
    IWidget* hitTest(int x, int y) override;

    //Handlers internos (override en subclase). Default = no-op.
    //Los que retornan bool: `true` = consumido, corta el bubbling; `false`
    //= no consumido, el dispatcher intenta el parent. Default false → un
    //widget pasivo permite que el evento suba.
    //Los void (Enter/Leave/Focus/Blur/Resize) son notificaciones puras.
    virtual void onPaint      (PaintContext& ctx) { (void)ctx; }
    virtual void onResize     () {}
    virtual bool onMouseDown  (int x, int y) { (void)x; (void)y; return false; }
    virtual bool onMouseUp    (int x, int y) { (void)x; (void)y; return false; }
    virtual bool onMouseMove  (int x, int y) { (void)x; (void)y; return false; }
    virtual void onMouseEnter () {}
    virtual void onMouseLeave () {}
    virtual bool onMouseWheel (int delta) { (void)delta; return false; }
    virtual bool onKeyDown    (int key) { (void)key; return false; }
    virtual bool onKeyUp      (int key) { (void)key; return false; }
    //Rich key handler — keycode fisico + modifier bitfield + codepoint.
    //Default no-op (retorna false). Widgets que necesiten distinguir teclas
    //fisicas (flechas, F-keys, atajos con MOD_CTRL/ALT/etc.) overriden esto.
    //Los widgets solo-caracter siguen con onKeyDown/onKeyUp — el dispatch cae
    //al legacy si onKeyEvent devuelve false.
    virtual bool onKeyEvent   (unsigned int keycode, unsigned int modifiers,
                               unsigned int codepoint, bool pressed) {
        (void) keycode; (void) modifiers; (void) codepoint; (void) pressed;
        return false;
    }
    virtual void onFocus      () {}
    virtual void onBlur       () {}
    //Reposiciona children. Default: delega al ILayoutManager si hay uno
    //asignado via setLayout; sino no-op (los children mantienen los
    //bounds que se les asigno). Un subclase que quiera layout hardcoded
    //(sin plugin) puede override sin llamar al base.
    virtual void doLayout     ();

    //Decoradores de chrome visual. Ownership transferido en addDecorator.
    //removeDecorator saca de la lista pero NO borra (ver bloque OWNERSHIP).
    void addDecorator   (IWidgetDecorator* d);
    void removeDecorator(IWidgetDecorator* d);

    //Notificaciones app-facing (asigna la app, dispara la base).
    WidgetCallback* clicked   = 0;
    MouseCallback*  mouseDown = 0;
    KeyCallback*    keyDown   = 0;
    WidgetCallback* focused   = 0;
    WidgetCallback* resized   = 0;

    //API extra
    void      requestFocus();
    Gpoint    mapToParent(const Gpoint& local) const;
    Gpoint    mapToRoot  (const Gpoint& local) const;
    Gpoint    mapToLocal (const Gpoint& global) const;
    IWidget*  root();                          //walk hasta parent==nullptr

    //Getters/setters de campos extra
    int  cursor() const { return _cursor; }
    void setCursor(int c) { _cursor = c; }

    //Layout: asigna una estrategia; borra la previa (owned). Dispara
    //doLayout inmediato para que los children queden posicionados.
    //Pasar 0 = quita el layout (children quedan estaticos donde esten).
    void            setLayout(ILayoutManager* l);
    ILayoutManager* layout() const { return _layout; }

protected:
    //Recalcula _clientRect en base a _bounds. Default: clientRect =
    //(0, 0, w, h) — sin decoraciones. Subclases con borde/titulo overriden.
    virtual void recomputeClientRect();

    //Invalida solo los 4 bordes de 1px del perimetro del widget (top, right,
    //bottom, left). Uso tipico: onFocus/onBlur de widgets que dibujan un
    //focus outline de 1px — permite actualizarlo sin invalidar el interior.
    //Suele combinarse con invalidate del item seleccionado (color activo/
    //inactivo). Ahorro tipico ~15x vs invalidate() completo.
    void invalidateFocusOutline();

    //Pinta los children en orden de la lista, aplicando push/pop de
    //offset+clip para que cada child pinte desde (0,0) local. Hook
    //virtual: subclases con orden custom (background → algunos children
    //→ overlay → mas children — p.ej. ScrollView, Splitter) overriden
    //dispatchPaint completo y llaman paintChildren en el momento que
    //toque, o iteran _children a mano.
    virtual void paintChildren(PaintContext& ctx);

    Grect            _bounds;
    Grect            _clientRect;
    IWidget*         _parent;
    Clist<IWidget*>  _children;
    bool             _visible;
    bool             _enabled;
    int              _cursor;
    //Estado de press: seteado en MouseDown, limpiado en MouseUp. Usado
    //para el semantico de click (solo dispara `clicked` si venimos de
    //un Down previo Y el Up cayo dentro del widget).
    bool             _pressed;
    //Layout manager owned. Aplicado por doLayout() default. 0 = sin
    //layout (children estaticos, mantienen bounds asignados por caller).
    ILayoutManager*          _layout;
    //Peso stretch para layouts de stack. 0 = fijo (usa preferredSize).
    int                      _stretchFactor;
    //Cadena de decoradores owned. Borrados en dtor antes que _children.
    Clist<IWidgetDecorator*> _decorators;
    //Debug: contador de paints. Mutable porque paintCount() es const pero
    //dispatchPaint no — el incremento vive en dispatchPaint (no const), asi
    //que mutable NO es realmente necesario. Se deja `unsigned int` simple.
    unsigned int _paintCount;
};

#endif
