#include "gheaderview.h"
#include "../../basics/canvasPainter.h"
#include "../core/theme.h"
#include <string.h>

GHeaderView::GHeaderView(int x, int y, int w, int h)
    : GWidget(x, y, w, h),
      _columnModel(0),
      _font(0),
      _hovered(-1),
      columnClicked(0) {
}

void GHeaderView::setColumnModel(GColumnModel* cm) {
    _columnModel = cm;
    invalidate();
}

void GHeaderView::setFont(Gfont* f) {
    _font = f;
    invalidate();
}

Gsize GHeaderView::preferredSize() const {
    if (!visible() || !_columnModel) return Gsize(_bounds.width(), 0);
    const Theme& t = Theme::defaultTheme();
    return Gsize(_columnModel->totalWidth(), t.headerView.height);
}

void GHeaderView::onPaint(PaintContext& ctx) {
    if (!ctx.canvas || !ctx.theme) return;
    const HeaderViewStyle& hs = ctx.theme->headerView;

    ctx.canvas->drawRect(ctx.widgetRect, hs.background);

    if (!_columnModel) return;

    int visN = _columnModel->visibleCount();
    for (int c = 0; c < visN; c++) {
        GColumn* col = _columnModel->visibleColumn(c);
        if (!col) continue;

        Grect cellRect(ctx.widgetRect.x() + col->xOffset,
                       ctx.widgetRect.y(),
                       col->width,
                       ctx.widgetRect.height());

        //Hover
        if (c == _hovered)
            ctx.canvas->drawRect(cellRect, hs.backgroundHover);

        //Texto del título
        if (_font) {
            bool isSorted = (strcmp(_columnModel->sortColumnId(),
                                    col->id.c_str()) == 0);
            int textW = isSorted ? cellRect.width() - hs.textPadding - _font->height
                                 : cellRect.width() - hs.textPadding;
            Grect textRect(cellRect.x() + hs.textPadding, cellRect.y(),
                           textW, cellRect.height());
            if (!textRect.isEmpty())
                ctx.canvas->drawText(textRect, 0, _font,
                                     col->title, hs.text, talignTopLeft);

            //Indicador de sort: '^' (asc) o 'v' (desc)
            if (isSorted) {
                char indicator = _columnModel->sortAscending() ? '^' : 'v';
                int  indX = cellRect.right() - hs.textPadding - _font->height;
                int  indY = cellRect.y() + (cellRect.height() - _font->height) / 2;
                Grect indRect(indX, indY, _font->height, _font->height);
                ctx.canvas->drawGlyp(indRect, 0, _font, indicator, hs.text);
            }
        }

        //Separador derecho
        ctx.canvas->drawRect(Grect(cellRect.right(), ctx.widgetRect.y(),
                                   1, ctx.widgetRect.height()),
                             hs.separator);
    }

    //Borde inferior
    ctx.canvas->drawRect(Grect(ctx.widgetRect.x(),
                               ctx.widgetRect.bottom(),
                               ctx.widgetRect.width(), 1),
                         hs.separator);
}

bool GHeaderView::onMouseDown(int x, int y) {
    (void)y;
    if (!_columnModel || !columnClicked) return false;
    int idx = hitColumn(x);
    if (idx < 0) return false;
    GColumn* col = _columnModel->visibleColumn(idx);
    if (col) columnClicked(this, col);
    return true;
}

bool GHeaderView::onMouseMove(int x, int y) {
    (void)y;
    int idx = hitColumn(x);
    if (idx != _hovered) {
        _hovered = idx;
        invalidate();
    }
    return true;
}

void GHeaderView::onMouseLeave() {
    if (_hovered != -1) {
        _hovered = -1;
        invalidate();
    }
}

int GHeaderView::hitColumn(int x) const {
    if (!_columnModel) return -1;
    int visN = _columnModel->visibleCount();
    for (int c = 0; c < visN; c++) {
        GColumn* col = _columnModel->visibleColumn(c);
        if (!col) continue;
        if (x >= col->xOffset && x < col->xOffset + col->width)
            return c;
    }
    return -1;
}
