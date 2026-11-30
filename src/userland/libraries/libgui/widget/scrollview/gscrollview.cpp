#include "gscrollview.h"
#include "../core/theme.h"
#include "../core/paintcontext.h"
#include "../../basics/canvasPainter.h"

GScrollView::GScrollView(int x, int y, int w, int h)
    : GWidget(x, y, w, h),
      _content(0), _vBar(0), _hBar(0),
      _scrollX(0), _scrollY(0),
      _viewportRect(0, 0, w, h),
      _hPolicy(spAuto), _vPolicy(spAuto),
      _contentSize(0, 0)
{
    const int thick = 14; // posicionamiento inicial; updateLayout reajusta al pintar
    _vBar = new GScrollBar(w - thick, 0, thick, h, GScrollBar::Vertical);
    _hBar = new GScrollBar(0, h - thick, w - thick, thick, GScrollBar::Horizontal);
    _vBar->valueChanged = &GScrollView::onVBarChanged;
    _hBar->valueChanged = &GScrollView::onHBarChanged;
    addChild(_vBar);
    addChild(_hBar);
    _vBar->setVisible(false);
    _hBar->setVisible(false);
}

void GScrollView::setContent(IWidget *w)
{
    if (_content)
    {
        removeChild(_content); // desconecta del árbol, limpia foco si era necesario
        delete _content;
    }
    _content = w;
    if (_content)
        addChild(_content);
    updateLayout();
}

void GScrollView::setHorizontalPolicy(ScrollPolicy p)
{
    if (_hPolicy == p)
        return;
    _hPolicy = p;
    updateLayout();
}

void GScrollView::setVerticalPolicy(ScrollPolicy p)
{
    if (_vPolicy == p)
        return;
    _vPolicy = p;
    updateLayout();
}

void GScrollView::scrollTo(int x, int y)
{
    _scrollX = x;
    _scrollY = y;
    clampScroll();
    _vBar->setValue(_scrollY);
    _hBar->setValue(_scrollX);
    applyScroll();
    invalidate();
}

void GScrollView::contentSizeChanged()
{
    updateLayout();
    invalidate();
}

Gsize GScrollView::preferredSize() const
{
    return _bounds.size();
}

void GScrollView::onResize()
{
    updateLayout();
}

void GScrollView::clampScroll()
{
    int maxX = (_contentSize.width() > _viewportRect.width())
                   ? _contentSize.width() - _viewportRect.width()
                   : 0;
    int maxY = (_contentSize.height() > _viewportRect.height())
                   ? _contentSize.height() - _viewportRect.height()
                   : 0;
    if (_scrollX < 0)
        _scrollX = 0;
    if (_scrollX > maxX)
        _scrollX = maxX;
    if (_scrollY < 0)
        _scrollY = 0;
    if (_scrollY > maxY)
        _scrollY = maxY;
}

void GScrollView::applyScroll()
{
    if (!_content)
        return;
    _content->setBounds(Grect(-_scrollX, -_scrollY,
                              _contentSize.width(), _contentSize.height()));
}

void GScrollView::updateLayout()
{
    if (!_content)
    {
        _viewportRect = Grect(0, 0, _bounds.width(), _bounds.height());
        _vBar->setVisible(false);
        _hBar->setVisible(false);
        return;
    }
    _contentSize = _content->preferredSize();
    int thick = _vBar->thickness();
    int tw = _bounds.width(), th = _bounds.height();

    // bucle convergente: la aparición de V puede hacer necesaria H y viceversa
    bool needV = false, needH = false, prevV, prevH;
    do
    {
        prevV = needV;
        prevH = needH;
        needV = (_vPolicy == spAlwaysOn) ||
                (_vPolicy == spAuto && _contentSize.height() > (th - (needH ? thick : 0)));
        needH = (_hPolicy == spAlwaysOn) ||
                (_hPolicy == spAuto && _contentSize.width() > (tw - (needV ? thick : 0)));
    } while (needV != prevV || needH != prevH);

    int vpW = tw - (needV ? thick : 0);
    int vpH = th - (needH ? thick : 0);
    _viewportRect = Grect(0, 0, vpW, vpH);

    _vBar->setVisible(needV);
    if (needV)
    {
        int maxV = _contentSize.height() - vpH;
        if (maxV < 0)
            maxV = 0;
        _vBar->setBounds(Grect(vpW, 0, thick, vpH));
        _vBar->setMinimum(0);
        _vBar->setMaximum(maxV);
        _vBar->setPageSize(vpH);
    }
    _hBar->setVisible(needH);
    if (needH)
    {
        int maxH = _contentSize.width() - vpW;
        if (maxH < 0)
            maxH = 0;
        _hBar->setBounds(Grect(0, vpH, vpW, thick));
        _hBar->setMinimum(0);
        _hBar->setMaximum(maxH);
        _hBar->setPageSize(vpW);
    }

    clampScroll();
    applyScroll();
}

void GScrollView::onPaint(PaintContext &ctx)
{
    ctx.canvas->drawRect(ctx.widgetRect, ctx.theme->panel.background);
    if (_vBar->visible() && _hBar->visible())
    {
        int thick = ctx.theme->scrollbar.thickness;
        Grect corner(_viewportRect.width(), _viewportRect.height(), thick, thick);
        ctx.canvas->drawRect(corner, ctx.theme->scrollbar.track);
    }
}

void GScrollView::paintChildren(PaintContext &ctx)
{
    for (Cnode<IWidget *> *n = _children.headNode();
         n;
         n = n->getNext())
    {

        IWidget *child = n->getData();

        if (!child->visible())
            continue;
        Grect cb = child->bounds();
        Grect cdmg = ctx.damage & cb;
        if (cdmg.isEmpty())
            continue;

        PaintContext cc = ctx;
        cc.damage = Grect(cdmg.x() - cb.x(), cdmg.y() - cb.y(),
                          cdmg.width(), cdmg.height());

        if (child == _content)
        {
            // clip al viewport antes del offset del scroll
            ctx.canvas->save();
            ctx.canvas->intersectClip(_viewportRect);
            ctx.canvas->translate(cb.x(), cb.y());
            ctx.canvas->intersectClip(Grect(0, 0, cb.width(), cb.height()));
            child->dispatchPaint(cc);
            ctx.canvas->restore();
        }
        else
        {
            ctx.canvas->pushOffset(cb.x(), cb.y());
            ctx.canvas->pushClip(Grect(0, 0, cb.width(), cb.height()));
            child->dispatchPaint(cc);
            ctx.canvas->popClip();
            ctx.canvas->popOffset();
        }
    }
}

IWidget *GScrollView::hitTest(int x, int y)
{
    if (!_visible)
        return 0;
    if (!_bounds.contains(x, y))
        return 0;
    int lx = x - _bounds.x(), ly = y - _bounds.y();
    // scrollbars primero (z-order superior), saltando el content
    for (int i = _children.count() - 1; i >= 0; i--)
    {
        IWidget *child = _children.getItem(i);
        if (child == _content)
            continue;
        if (!child->visible())
            continue;
        IWidget *hit = child->hitTest(lx, ly);
        if (hit)
            return hit;
    }
    // contenido solo dentro del viewport
    if (_content && _viewportRect.contains(lx, ly))
    {
        IWidget *hit = _content->hitTest(lx, ly);
        if (hit)
            return hit;
    }
    return this;
}

bool GScrollView::onMouseWheel(int delta)
{
    if (_vBar->visible())
    {
        _vBar->onMouseWheel(delta);
        return true;
    }
    if (_hBar->visible())
    {
        _hBar->onMouseWheel(delta);
        return true;
    }
    return false;
}

void GScrollView::ensureVisible(const Grect &r)
{
    int newX = _scrollX, newY = _scrollY;
    int vpW = _viewportRect.width(), vpH = _viewportRect.height();
    if (r.x() < newX)
        newX = r.x();
    if (r.right() > newX + vpW - 1)
        newX = r.right() - vpW + 1;
    if (r.y() < newY)
        newY = r.y();
    if (r.bottom() > newY + vpH - 1)
        newY = r.bottom() - vpH + 1;
    scrollTo(newX, newY);
}

void GScrollView::ensureVisible(IWidget *w)
{
    if (!w || !_content)
        return;
    int cx = 0, cy = 0;
    const IWidget *cur = w;
    while (cur && cur != _content)
    {
        cx += cur->bounds().x();
        cy += cur->bounds().y();
        cur = cur->parent();
    }
    if (cur != _content)
        return;
    ensureVisible(Grect(cx, cy, w->bounds().width(), w->bounds().height()));
}

void GScrollView::invalidate(const Grect &localRect)
{
    // Cuando un descendiente del _content invalida, el bubble llega aca con
    // el rect en coords del scrollview local, ya sumado con (-scrollX, -scrollY)
    // porque _content.bounds = (-scrollX, -scrollY, cw, ch) (ver applyScroll).
    // Widgets del content scrolled FUERA del viewport visible generan rects
    // con coords negativas o mayores que la altura del scrollview — sin
    // clipeo aca bubblean al root y aterrizan sobre los widgets vecinos
    //(sintoma: al scrollear el fileExplorer, la franja de damage subia
    // sobre los botones y los hacia parpadear).
    //
    // Clipear al bounds local (0,0,w,h) — cubre viewport + banda de scrollbars.
    // No usar solo _viewportRect: los scrollbars son children directos con
    // bubbles legitimos dentro del bounds pero fuera del viewport.
    Grect localBounds(0, 0, _bounds.width(), _bounds.height());
    Grect clipped = localRect & localBounds;
    if (clipped.isEmpty())
        return;
    GWidget::invalidate(clipped);
}

void GScrollView::onVBarChanged(IWidget *sender)
{
    GScrollView *sv = static_cast<GScrollView *>(sender->parent());
    sv->_scrollY = sv->_vBar->value();
    sv->applyScroll();
    sv->invalidate();
}

void GScrollView::onHBarChanged(IWidget *sender)
{
    GScrollView *sv = static_cast<GScrollView *>(sender->parent());
    sv->_scrollX = sv->_hBar->value();
    sv->applyScroll();
    sv->invalidate();
}
