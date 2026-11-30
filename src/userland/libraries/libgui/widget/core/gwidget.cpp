#include "gwidget.h"
#include "ilayoutmanager.h"
#include "../basics/canvasPainter.h"

GWidget::GWidget(int x, int y, int width, int height)
    : _bounds(x, y, width, height),
      _clientRect(0, 0, width, height),
      _parent(0),
      _visible(true),
      _enabled(true),
      _cursor(0),
      _pressed(false),
      _layout(0),
      _stretchFactor(0),
      _paintCount(0) {}

GWidget::~GWidget() {
    //Decoradores primero: no dependen de children ni de layout.
    while (_decorators.count()) {
        IWidgetDecorator* d = _decorators.removeFirst();
        delete d;
    }
    //Owning children: dtor recursivo. Rompemos el vinculo parent
    //ANTES de destruir cada child — asi el ~child ve parent()==0 en vez
    //de un padre que ya esta corriendo su propio dtor. removeFirst
    //saca el nodo de _children y devuelve el puntero.
    while (_children.count()) {
        IWidget* child = _children.removeFirst();
        child->setParent(0);
        delete child;
    }
    //Layout es owned; se borra despues de los children (los children ya
    //no necesitan repositioning porque estan siendo destruidos).
    delete _layout;
}

void GWidget::setBounds(const Grect& b) {
    if (b == _bounds) return;                //nada cambio — evita cascada inutil
    Grect oldBounds = _bounds;
    bool sizeChanged = (b.width() != _bounds.width() ||
                        b.height() != _bounds.height());
    _bounds = b;
    recomputeClientRect();
    if (sizeChanged) {
        doLayout();
        onResize();
        if (resized) resized(this);
    }
    //Invalidar rect viejo + nuevo en el padre. Sin esto, mover un widget
    //(setBounds con position diferente pero mismo size) deja el area vieja
    //con contenido stale del padre — visible como "estela" tras un doLayout
    //que reposiciona hermanos (bug reportado: cambio de view mode en
    //fileExplorer con header toggle disparaba re-layout del rightPanel que
    //dejaba franjas sin invalidar). Los dos rects se coalescen naturalmente
    //en WidgetRoot::_dirty via DamageRegion::add (merge por interseccion).
    if (_parent) _parent->invalidate(oldBounds | b);
}

void GWidget::recomputeClientRect() {
    _clientRect = Grect(0, 0, _bounds.width(), _bounds.height());
}

void GWidget::invalidateFocusOutline() {
    //4 bordes 1px del perimetro — cubren el rect del focus outline que dibujan
    //los renderers (borderColor(1, widgetRect, focusOutline)). Uso desde
    //onFocus/onBlur para actualizar solo el outline sin invalidar el interior.
    //Ver: TreeViewRenderer::paint line 38-39, ListViewRenderer::paint line 59-60.
    int w = _bounds.width(), h = _bounds.height();
    if (w <= 0 || h <= 0) return;
    invalidate(Grect(0,     0,     w, 1));   //top
    invalidate(Grect(0,     h - 1, w, 1));   //bottom
    invalidate(Grect(0,     0,     1, h));   //left
    invalidate(Grect(w - 1, 0,     1, h));   //right
}

void GWidget::addChild(IWidget* w) {
    if (!w) return;
    //Reparent limpio: si el widget ya vive en otro contenedor, lo saca de
    //ahi primero — evita que el mismo puntero termine en dos _children
    //list (que reventaria en el dtor). Auto-detach vs return silencioso:
    //hace lo obvio (mover el widget), no se queda en el limbo.
    if (w->parent()) w->parent()->removeChild(w);
    //parent PRIMERO, lista despues — asi el arbol nunca esta en un estado
    //donde el child aparece en _children pero todavia no reconoce a su
    //parent. Codigo que reacciona a "child recibido" (p.ej. onResize del
    //padre que reajusta layout) ve el arbol consistente.
    w->setParent(this);
    _children.add(w);
}

void GWidget::removeChild(IWidget* w) {
    if (!w) return;
    //Limpiar foco ANTES de romper el vinculo: hasFocus() camina via parent(),
    //que aun apunta a nosotros en este punto. Despues de setParent(0) ya no
    //podriamos detectarlo y _focused quedaria dangling en el FocusManager.
    if (w->hasFocus()) root()->setFocus(0);
    _children.remove(w);
    w->setParent(0);
}

void GWidget::setVisible(bool v) {
    if (_visible == v) return;
    _visible = v;
    if (_parent) invalidate();   //parent debe repintar donde estabamos
}

void GWidget::setEnabled(bool v) {
    if (_enabled == v) return;
    _enabled = v;
    invalidate();
}

IWidget* GWidget::focusedWidget() const {
    //Delega al parent. Solo WidgetRoot overriden con estado real.
    return _parent ? _parent->focusedWidget() : 0;
}

bool GWidget::hasFocus() const {
    return focusedWidget() == this;
}

void GWidget::requestFocus() {
    root()->setFocus(this);
}

void GWidget::invalidate() {
    if (!_parent) return;                 //no attached; nadie recibe
    _parent->invalidate(_bounds);         //_bounds ya esta en coords del padre
    //Despierta el main loop por si estamos siendo llamados desde otro thread
    //(timer local). En el main thread es un round-trip vacio inocuo.
    IWidget* r = root();
    if (r) r->wake();
}

void GWidget::invalidate(const Grect& localRect) {
    if (!_parent) return;
    //Traducir de local (0,0 = mi client top-left) a coords del padre
    //(sumo mi bounds.origin). MVP: sin decoraciones, client==bounds full.
    Grect parentRect(localRect.x() + _bounds.x(),
                     localRect.y() + _bounds.y(),
                     localRect.width(),
                     localRect.height());
                     
    _parent->invalidate(parentRect);
    IWidget* r = root();
    if (r) r->wake();
}

bool GWidget::dispatchPaint(PaintContext& ctx) {
    if (!_visible) return false;
    //Debug counter — inc siempre (cost despreciable). Consumido por
    //WidgetRoot::dumpTree para detectar widgets que se repintan de mas.
    _paintCount++;

    //Rellenar campos de contexto para renderers: widgetRect/enabled/dpi
    //se recalculan por widget para que onPaint siempre los vea actualizados.
    ctx.widgetRect  = Grect(0, 0, _clientRect.width(), _clientRect.height());
    ctx.widgetState = _enabled ? wstNone : wstDisabled;
    ctx.dpi         = 96;

    for (int i = 0; i < _decorators.count(); i++)
        _decorators.getItem(i)->paintBefore(ctx, this);

    onPaint(ctx);
    paintChildren(ctx);

    for (int i = _decorators.count() - 1; i >= 0; i--)
        _decorators.getItem(i)->paintAfter(ctx, this);

    return true;
}

void GWidget::addDecorator(IWidgetDecorator* d) {
    if (d) _decorators.add(d);
}

void GWidget::removeDecorator(IWidgetDecorator* d) {
    _decorators.remove(d);
}

void GWidget::paintChildren(PaintContext& ctx) {
    for (Cnode<IWidget*>* n = _children.headNode(); n; n = n->getNext()) {
        IWidget* child = n->getData();
        Grect cb = child->bounds();
        //Damage en coords del PADRE (donde vive cb): intersect y despues
        //traduce a coords locales del child (restando cb.origin).
        Grect childDamageParent = ctx.damage & cb;
        if (childDamageParent.isEmpty()) continue;
        //Nuevo ctx para el child: mismo canvas, damage traducido a local.
        //theme y dpi se propagan del padre; widgetRect/enabled se fijan
        //en el dispatchPaint del propio child antes de su onPaint.
        PaintContext childCtx;
        childCtx.canvas = ctx.canvas;
        childCtx.theme  = ctx.theme;
        childCtx.dpi    = ctx.dpi;
        childCtx.damage = Grect(childDamageParent.x() - cb.x(),
                                childDamageParent.y() - cb.y(),
                                childDamageParent.width(),
                                childDamageParent.height());
        //Empuja al child al canvas: cuando llegue a onPaint el (0,0) local
        //apunta a su top-left. pushClip corta al bounds del child en
        //coords locales — impide bleed si el child pinta fuera.
        ctx.canvas->pushOffset(cb.x(), cb.y());
        ctx.canvas->pushClip(Grect(0, 0, cb.width(), cb.height()));
        child->dispatchPaint(childCtx);
        ctx.canvas->popClip();
        ctx.canvas->popOffset();
    }
}

bool GWidget::dispatchMouse(int cmd, int x, int y) {
    if (!_visible || !_enabled) return false;
    //Sin hit-test recursivo aqui: el WidgetRoot rutea directo al leaf
    //(via su hitTest + captura en MouseDown). dispatchMouse solo llama
    //los handlers del widget destino y decide si consume.
    //
    //Callbacks (mouseDown, keyDown) disparan siempre que el evento
    //llegue al widget — no dependen de consumacion. `clicked` es
    //diferente: solo si hubo Down previo Y el Up cae dentro del widget
    //(semantico de click "cancelable" si arrastras fuera antes de soltar).
    bool consumed = false;
    switch (cmd) {
        case kWiMouseDown:
            _pressed = true;
            consumed = onMouseDown(x, y);
            if (mouseDown) mouseDown(this, x, y);
            break;
        case kWiMouseUp: {
            bool wasPressed = _pressed;
            _pressed = false;
            consumed = onMouseUp(x, y);
            //Coords locales: (0,0)..(width,height) es "dentro". Con captura,
            //el Up puede llegar con coords fuera de ese rango.
            bool insideLocal = (x >= 0 && x < _bounds.width() &&
                                y >= 0 && y < _bounds.height());
            if (wasPressed && insideLocal && clicked) clicked(this);
            break;
        }
        case kWiMouseMove:
            consumed = onMouseMove(x, y);
            break;
        case kWiMouseEnter:
            onMouseEnter();
            break;
        case kWiMouseLeave:
            onMouseLeave();
            break;
        case kWiMouseWheel:
            consumed = onMouseWheel(x);
            if (!consumed && _parent)
                consumed = _parent->dispatchMouse(kWiMouseWheel, x, 0);
            break;
        default:
            break;
    }
    return consumed;
}

bool GWidget::dispatchKey(int cmd, int key) {
    if (!_visible || !_enabled) return false;
    bool consumed = false;
    switch (cmd) {
        case kWiKeyDown:
            consumed = onKeyDown(key);
            if (keyDown) keyDown(this, key);
            break;
        case kWiKeyUp:
            consumed = onKeyUp(key);
            break;
        default:
            break;
    }
    return consumed;
}

bool GWidget::dispatchKeyEvent(int cmd, unsigned int kc, unsigned int mods,
                               unsigned int cp) {
    if (!_visible || !_enabled) return false;
    bool pressed = (cmd == kWiKeyDown);
    //Intento rich primero — permite distinguir arrows/F-keys/atajos.
    if (onKeyEvent(kc, mods, cp, pressed)) return true;
    //Fallback legacy: solo si el codepoint es un caracter valido. Pasar
    //KEY_NONE_CP (0xFFFFFFFF) al viejo onKeyDown(int) no tiene sentido —
    //los widgets legacy asumen que "key" es un caracter procesable.
    if (cp == 0xFFFFFFFFu) return false;
    return dispatchKey(cmd, (int) cp);
}

IWidget* GWidget::hitTest(int x, int y) {
    if (!_visible) return 0;
    if (!_bounds.contains(x, y)) return 0;
    //Coords locales para recurrir a children (via IWidget puro).
    int lx = x - _bounds.x(), ly = y - _bounds.y();
    for (Cnode<IWidget*>* n = _children.tailNode(); n; n = n->getPrev()) {
        IWidget* hit = n->getData()->hitTest(lx, ly);
        if (hit) return hit;
    }
    return this;
}

Gpoint GWidget::mapToParent(const Gpoint& local) const {
    return Gpoint(local.x() + _bounds.x(), local.y() + _bounds.y());
}

Gpoint GWidget::mapToRoot(const Gpoint& local) const {
    //Walk via IWidget puro: bounds() + parent() son parte del contrato.
    //Sin cast — el arbol puede tener impls no-GWidget si respetan IWidget.
    Gpoint p = local;
    const IWidget* w = this;
    while (w) {
        Grect b = w->bounds();
        p = Gpoint(p.x() + b.x(), p.y() + b.y());
        w = w->parent();
    }
    return p;
}

Gpoint GWidget::mapToLocal(const Gpoint& global) const {
    //Suma acumulada de offsets desde root hasta yo, restado al global.
    Gpoint origin = mapToRoot(Gpoint(0, 0));
    return Gpoint(global.x() - origin.x(), global.y() - origin.y());
}

IWidget* GWidget::root() {
    IWidget* w = this;
    while (w->parent()) w = w->parent();
    return w;
}

void GWidget::setLayout(ILayoutManager* l) {
    if (_layout == l) return;
    delete _layout;
    _layout = l;
    doLayout();   //aplica el nuevo layout inmediato
}

void GWidget::doLayout() {
    //Delegate al manager si hay uno; sino no-op (los children conservan
    //los bounds que se les asigno via setBounds — modo "layout fijo").
    if (_layout) _layout->arrange(this);
}

Gsize GWidget::preferredSize() const {
    //Container con layout: delega (layout suma/max sus children segun
    //estrategia). Leaf sin preferencia especifica: bounds actual —
    //subclases (Button, Label) overriden con calculo real.
    if (_layout) return _layout->preferredSize(this);
    return _bounds.size();
}
