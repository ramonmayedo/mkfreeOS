#ifndef ABSOLUTELAYOUT_H
#define ABSOLUTELAYOUT_H
#include "../core/ilayoutmanager.h"

//Layout no-op: los children mantienen los bounds que se les asigno
//manualmente. Semanticamente equivalente a `no tener layout`, pero
//explicito — usar cuando la app hace posicionamiento a mano (editores
//graficos, canvases SCADA, drag & drop de nodos).
class AbsoluteLayout : public ILayoutManager {
public:
    void  arrange(IWidget* container) override;
    Gsize preferredSize(const IWidget* container) override;
};

#endif
