#include "horizontallayout.h"
#include "../core/iwidget.h"

void HorizontalLayout::computeCrossAxis(const Grect& cr, int prefH,
                                        int& outY, int& outH) const {
    switch (_vAlign) {
        case laFill:   outH = cr.height(); outY = cr.y();                              break;
        case laStart:  outH = prefH;       outY = cr.y();                              break;
        case laCenter: outH = prefH;       outY = cr.y() + (cr.height() - prefH) / 2;  break;
        case laEnd:    outH = prefH;       outY = cr.y() + cr.height() - prefH;        break;
        default:       outH = cr.height(); outY = cr.y();                              break;
    }
}

void HorizontalLayout::arrange(IWidget* container) {
    Grect cr = container->clientRect();
    const Clist<IWidget*>& kids = container->children();
    int n = kids.count();
    if (n == 0) return;

    //Pass 1: separar fijos vs stretch en el eje X.
    int fixedW     = 0;
    int stretchSum = 0;
    for (int i = 0; i < n; i++) {
        IWidget* c = kids.getItem(i);
        int sf = c->stretchFactor();
        if (sf > 0) stretchSum += sf;
        else        fixedW     += c->preferredSize().width();
    }
    int remaining = cr.width() - fixedW - _spacing * (n - 1);
    if (remaining < 0) remaining = 0;

    //Pass 2: asignar. Alineacion en Y segun politica.
    int x = cr.x();
    for (int i = 0; i < n; i++) {
        IWidget* c = kids.getItem(i);
        int sf = c->stretchFactor();
        int w = (sf > 0 && stretchSum > 0)
                ? (remaining * sf) / stretchSum
                : c->preferredSize().width();
        int y, h;
        computeCrossAxis(cr, c->preferredSize().height(), y, h);
        c->setBounds(Grect(x, y, w, h));
        x += w + _spacing;
    }
}

Gsize HorizontalLayout::preferredSize(const IWidget* container) {
    const Clist<IWidget*>& kids = container->children();
    int n = kids.count();
    int totalW = 0, maxH = 0;
    for (int i = 0; i < n; i++) {
        Gsize ps = kids.getItem(i)->preferredSize();
        totalW += ps.width();
        if (ps.height() > maxH) maxH = ps.height();
    }
    if (n > 1) totalW += _spacing * (n - 1);
    return Gsize(totalW, maxH);
}
