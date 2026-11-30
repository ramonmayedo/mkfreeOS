#ifndef HORIZONTALLAYOUT_H
#define HORIZONTALLAYOUT_H
#include "../core/ilayoutmanager.h"
#include "../../basics/grect.h"

//Stack de children left→right. Simetrico a VerticalLayout.
//
//Distribucion horizontal:
//  - Widgets con stretchFactor()==0: usan preferredSize().width().
//  - Widgets con stretchFactor()>0: dividen el `remaining` proporcional
//    a su factor. `remaining = clientRect.width - sum(fixed widths)
//    - spacing*(n-1)`.
//
//Alineacion vertical (eje transversal) — politica del layout:
//  - laFill (default): alto = container height.
//  - laStart/Center/End: alto = preferredSize().height(), posicionado.
class HorizontalLayout : public ILayoutManager {
public:
    explicit HorizontalLayout(int spacing = 0)
        : _spacing(spacing), _vAlign(laFill) {}

    void  arrange(IWidget* container) override;
    Gsize preferredSize(const IWidget* container) override;

    void        setVerticalAlign(LayoutAlign a) { _vAlign = a; }
    LayoutAlign verticalAlign() const { return _vAlign; }
    int         spacing() const { return _spacing; }
    void        setSpacing(int s) { _spacing = s; }

private:
    void computeCrossAxis(const Grect& cr, int prefH, int& outY, int& outH) const;

    int         _spacing;
    LayoutAlign _vAlign;   //eje transversal (Y) — Fill default
};

#endif
