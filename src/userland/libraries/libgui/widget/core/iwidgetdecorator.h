#ifndef IWIDGETDECORATOR_H
#define IWIDGETDECORATOR_H
#include "paintcontext.h"

class IWidget;

//Chrome visual de un widget. Dos fases:
//  paintBefore: pinta ANTES del contenido (fondo, borde, sombra).
//  paintAfter:  pinta ENCIMA de todo, incluyendo children (focus, handles).
//IWidget* permite inspeccionar estado (hasFocus, enabled, bounds) sin cast.
//Ownership: GWidget owna sus decoradores; los borra en removeDecorator/dtor.
class IWidgetDecorator {
public:
    virtual ~IWidgetDecorator() {}
    virtual void paintBefore(PaintContext& ctx, IWidget* widget) { (void)ctx; (void)widget; }
    virtual void paintAfter (PaintContext& ctx, IWidget* widget) { (void)ctx; (void)widget; }
};

#endif
