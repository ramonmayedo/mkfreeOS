#ifndef GCONTROL_H
#define GCONTROL_H
#include "gwidget.h"

//Clase intermedia entre GWidget (pasivo) y los controles interactivos.
//Aporta:
//  - canFocus() = true (todos los controles aceptan teclado)
//  - _hovered: seteado/limpiado via onMouseEnter/Leave (generados por WidgetRoot)
//  - pressed(): acceso al _pressed de GWidget (gestionado por dispatchMouse)
//  - computeState(): calcula WidgetState completo para el renderer
class GControl : public GWidget {
public:
    GControl(int x, int y, int w, int h);

    bool canFocus() const override { return true; }
    bool pressed() const { return _pressed; }
    bool hovered() const { return _hovered; }

    void onMouseEnter() override;
    void onMouseLeave() override;

protected:
    bool _hovered;

    //Calcula el bitmask de flags activos leyendo el estado del control directamente.
    int computeState() const;
};

#endif
