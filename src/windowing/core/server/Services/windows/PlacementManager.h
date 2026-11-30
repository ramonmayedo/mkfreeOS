#ifndef PLACEMENTMANAGER_H
#define PLACEMENTMANAGER_H
#include <basics/grect.h>

//Calcula posiciones de menús y popups dentro del área de pantalla.
//Separa la responsabilidad de layout del WindowManager.
class PlacementManager {
public:
    //Devuelve la esquina superior-izquierda óptima para un popup anclado en
    //`anchor`, con dimensiones `popup`, confinado dentro de `screen`.
    static Gpoint placePopup(Gpoint anchor, Gsize popup, Grect screen);
};

#endif
