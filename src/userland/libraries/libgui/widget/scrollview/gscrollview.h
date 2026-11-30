#ifndef GSCROLLVIEW_H
#define GSCROLLVIEW_H
#include "../core/gwidget.h"
#include "../scrollbar/gscrollbar.h"

//_content ESTÁ en _children: el árbol gestiona su ciclo de vida.
//Se posiciona con bounds (-scrollX, -scrollY, ...) para que mapToRoot/mapToLocal
//funcionen correctamente sin modificar WidgetRoot. paintChildren aplica
//intersectClip(_viewportRect) sobre el contenido para que no pinte sobre los scrollbars.
class GScrollView : public GWidget {
public:
    enum ScrollPolicy { spAuto, spAlwaysOn, spAlwaysOff };

    GScrollView(int x, int y, int w, int h);

    void     setContent(IWidget* w);
    IWidget* content() const { return _content; }

    void setHorizontalPolicy(ScrollPolicy p);
    void setVerticalPolicy  (ScrollPolicy p);

    void scrollTo(int x, int y);
    int  scrollX() const { return _scrollX; }
    int  scrollY() const { return _scrollY; }

    Grect viewportRect() const { return _viewportRect; }

    void contentSizeChanged();

    void ensureVisible(const Grect& contentLocalRect);
    void ensureVisible(IWidget* descendant);

    Gsize    preferredSize() const override;
    void     onResize      ()                  override;
    void     onPaint       (PaintContext& ctx)  override;
    bool     onMouseWheel  (int delta)         override;
    IWidget* hitTest       (int x, int y)      override;

    //Bubble del invalidate: clipear a los bounds del scrollview antes de
    //propagar al padre. Necesario porque los descendientes del _content
    //traen rects con coords -scrollX/-scrollY (bounds del content) que
    //pueden caer fuera del scrollview y bleedle sobre widgets vecinos.
    //using preserva el override sin-args heredado de GWidget.
    void invalidate(const Grect& localRect) override;
    using GWidget::invalidate;

protected:
    void paintChildren(PaintContext& ctx) override;

private:
    IWidget*     _content;
    GScrollBar*  _vBar;
    GScrollBar*  _hBar;
    int          _scrollX, _scrollY;
    Grect        _viewportRect;
    ScrollPolicy _hPolicy, _vPolicy;
    Gsize        _contentSize;

    void updateLayout();
    void clampScroll();
    void applyScroll();

    static void onVBarChanged(IWidget* sender);
    static void onHBarChanged(IWidget* sender);
};

#endif
