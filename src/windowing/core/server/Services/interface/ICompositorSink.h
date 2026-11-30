#ifndef ICOMPOSITORSINK_H
#define ICOMPOSITORSINK_H
#include <basics/grect.h>

class Frame;

//Canal WM → compositor para invalidaciones. El WM (u otro subsistema) dice
//"esta region cambio" y el compositor decide cuando/como pintar (repaint
//inmediato hoy, dirty-rect list + timer 16ms manana, doble buffer + vsync
//despues, etc.).
//
//Semantica de cada metodo:
// - invalidateWindow(f)  : el contenido de la ventana `f` cambio en su totalidad;
//                         repintar la ventana + lo que este por encima.
// - invalidateRegion(r)  : un area arbitraria (screen coords) se ensucio;
//                         recomponer todas las ventanas que la intersecten.
// - invalidateAbove(r)   : se removio/movio algo en `r`; solo se necesita
//                         recomponer lo que estaba encima.
class ICompositorSink {
public:
    virtual ~ICompositorSink() {}
    virtual void invalidateWindow(Frame* frame) = 0;
    virtual void invalidateRegion(Grect rect)    = 0;
    virtual void invalidateAbove(Grect rect)     = 0;
};

#endif
