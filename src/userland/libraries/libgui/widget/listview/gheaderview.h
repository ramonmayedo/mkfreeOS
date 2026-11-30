#ifndef GHEADERVIEW_H
#define GHEADERVIEW_H
#include "../core/gwidget.h"
#include "gcolumn.h"
#include "../../basics/font.h"

// Barra de cabecera de columnas para GListView en modo vmDetails.
// Pinta títulos, indicador de sort (^/v) y líneas separadoras.
// Click en una columna dispara columnClicked para que la app llame al sort.
class GHeaderView : public GWidget {
public:
    GHeaderView(int x, int y, int w, int h);

    void setColumnModel(GColumnModel* cm);  // not owned
    void setFont(Gfont* f);

    typedef void (*ColumnClickCallback)(GHeaderView*, GColumn*);
    ColumnClickCallback columnClicked;

    Gsize preferredSize() const override;
    void  onPaint(PaintContext& ctx)  override;
    bool  onMouseDown(int x, int y)   override;
    bool  onMouseMove(int x, int y)   override;
    void  onMouseLeave()              override;

private:
    GColumnModel* _columnModel;  // not owned
    Gfont*        _font;         // not owned
    int           _hovered;      // displayIdx de la columna bajo el mouse

    int hitColumn(int x) const;
};

#endif
