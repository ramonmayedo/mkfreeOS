#include "absolutelayout.h"
#include "../core/iwidget.h"

void AbsoluteLayout::arrange(IWidget* container) {
    (void) container;   //no-op: children conservan sus bounds actuales
}

Gsize AbsoluteLayout::preferredSize(const IWidget* container) {
    //Bounding-box de los children — cuanto ocupan agregados. Empty si no
    //hay children (el container "no quiere" ningun tamano especifico).
    const Clist<IWidget*>& kids = container->children();
    int n = kids.count();
    Grect bb(0, 0, 0, 0);
    for (int i = 0; i < n; i++) {
        Grect cb = kids.getItem(i)->bounds();
        if (i == 0) bb = cb;
        else        bb |= cb;
    }
    return bb.size();
}
