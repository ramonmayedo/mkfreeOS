#include "verticallayout.h"
#include "../core/iwidget.h"

void VerticalLayout::computeCrossAxis(const Grect& cr, int prefW,
                                      int& outX, int& outW) const {
    switch (_hAlign) {
        case laFill:   outW = cr.width(); outX = cr.x();                             break;
        case laStart:  outW = prefW;      outX = cr.x();                             break;
        case laCenter: outW = prefW;      outX = cr.x() + (cr.width() - prefW) / 2;  break;
        case laEnd:    outW = prefW;      outX = cr.x() + cr.width() - prefW;        break;
        default:       outW = cr.width(); outX = cr.x();                             break;
    }
}

void VerticalLayout::arrange(IWidget* container) {
    Grect cr = container->clientRect();
    const Clist<IWidget*>& kids = container->children();
    int n = kids.count();
    if (n == 0) return;

    //Pass 1: separar fijos vs stretch. Fijos aportan altura conocida
    //(preferredSize); stretch aporta al pool que se distribuye despues.
    int fixedH     = 0;
    int stretchSum = 0;
    for (int i = 0; i < n; i++) {
        IWidget* c = kids.getItem(i);
        int sf = c->stretchFactor();
        if (sf > 0) stretchSum += sf;
        else        fixedH     += c->preferredSize().height();
    }
    int remaining = cr.height() - fixedH - _spacing * (n - 1);
    if (remaining < 0) remaining = 0;   //overflow: stretch reciben 0

    //Pass 2: asignar bounds. Widgets stretch reciben remaining*(sf/sum);
    //fijos toman preferredSize.height. Alineacion en X segun politica.
    int y = cr.y();
    for (int i = 0; i < n; i++) {
        IWidget* c = kids.getItem(i);
        int sf = c->stretchFactor();
        int h = (sf > 0 && stretchSum > 0)
                ? (remaining * sf) / stretchSum
                : c->preferredSize().height();
        int x, w;
        computeCrossAxis(cr, c->preferredSize().width(), x, w);
        c->setBounds(Grect(x, y, w, h));
        y += h + _spacing;
    }
}

Gsize VerticalLayout::preferredSize(const IWidget* container) {
    const Clist<IWidget*>& kids = container->children();
    int n = kids.count();
    int totalH = 0, maxW = 0;
    for (int i = 0; i < n; i++) {
        Gsize ps = kids.getItem(i)->preferredSize();
        totalH += ps.height();
        if (ps.width() > maxW) maxW = ps.width();
    }
    if (n > 1) totalH += _spacing * (n - 1);
    return Gsize(maxW, totalH);
}
