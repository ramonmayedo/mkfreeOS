#ifndef VERTICALLAYOUT_H
#define VERTICALLAYOUT_H
#include "../core/ilayoutmanager.h"
#include "../../basics/grect.h"

//Stack de children top→bottom.
//
//Distribucion vertical:
//  - Widgets con stretchFactor()==0: usan preferredSize().height().
//  - Widgets con stretchFactor()>0: dividen el `remaining` proporcional
//    a su factor. `remaining = clientRect.height - sum(fixed heights)
//    - spacing*(n-1)`.
//
//Alineacion horizontal (eje transversal) — politica del layout:
//  - laFill (default): ancho = container width.
//  - laStart/Center/End: ancho = preferredSize().width(), posicionado.
class VerticalLayout : public ILayoutManager {
public:
    explicit VerticalLayout(int spacing = 0)
        : _spacing(spacing), _hAlign(laFill) {}

    void  arrange(IWidget* container) override;
    Gsize preferredSize(const IWidget* container) override;

    void        setHorizontalAlign(LayoutAlign a) { _hAlign = a; }
    LayoutAlign horizontalAlign() const { return _hAlign; }
    int         spacing() const { return _spacing; }
    void        setSpacing(int s) { _spacing = s; }

private:
    //Aplica _hAlign al eje X. Devuelve (x, width) para el child dado
    //su preferredWidth y el clientRect del container.
    void computeCrossAxis(const Grect& cr, int prefW, int& outX, int& outW) const;

    int         _spacing;
    LayoutAlign _hAlign;   //eje transversal (X) — Fill default
};

#endif
