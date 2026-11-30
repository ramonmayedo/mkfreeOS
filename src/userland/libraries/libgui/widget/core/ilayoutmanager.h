#ifndef ILAYOUTMANAGER_H
#define ILAYOUTMANAGER_H
#include "../basics/gsize.h"

class IWidget;

//Alineacion en el eje transversal al stacking. VerticalLayout stackea en
//Y — la alineacion controla X (horizontal). HorizontalLayout al reves.
//Prefijo `la` para evitar polucion (misma convencion que `cs*`/`es*` del
//wire protocol).
enum LayoutAlign {
    laFill,     //estira al ancho/alto completo del container
    laStart,    //preferredSize, alineado a izq/arriba
    laCenter,   //preferredSize, centrado
    laEnd       //preferredSize, alineado a der/abajo
};

//Estrategia de layout de un contenedor. Dos responsabilidades:
//  - `arrange`: reposiciona los children del container usando el area
//    disponible (container->clientRect). Se dispara automatico desde
//    GWidget::doLayout() cuando el container cambia de tamano.
//  - `preferredSize`: cuanto quiere ocupar el container agregado
//    (suma/max de sus children segun la estrategia). CONTRATO: nunca
//    muta bounds ni estado; solo lee.
//
//Ownership: el container owna a su layout (delete en el dtor / al
//reemplazar via setLayout). Un layout no puede ser compartido entre
//containers; si se necesita reusar la estrategia, se hace una instancia
//por container (los layouts son objetos ligeros).
class ILayoutManager {
public:
    virtual ~ILayoutManager() {}
    virtual void  arrange(IWidget* container)             = 0;
    virtual Gsize preferredSize(const IWidget* container) = 0;
};

#endif
