#ifndef GPANEL_H
#define GPANEL_H
#include "../core/gwidget.h"

//Contenedor visual con fondo y borde opcional.
//Encoge clientRect por _padding para que los layouts de hijos no peguen
//contra el borde del panel. Hereda tree + dispatch + layout de GWidget.
class GPanel : public GWidget {
public:
    GPanel(int x, int y, int w, int h);

    void setBorderVisible(bool v);
    bool borderVisible() const { return _borderVisible; }

    void setPadding(int p);
    int  padding()    const { return _padding; }

    Gsize preferredSize() const override;
    void  onPaint      (PaintContext& ctx) override;

protected:
    void recomputeClientRect() override;

private:
    bool _borderVisible;
    int  _padding;
};

#endif
