#ifndef ICOLLECTIONLAYOUT_H
#define ICOLLECTIONLAYOUT_H
#include "../../basics/grect.h"
#include "../../basics/gsize.h"

class Gfont;

//Estrategia de layout para GListView. Cada modo de vista (List, Icons,
//Details, Tiles) tiene su propia implementación que calcula la posición de
//los ítems en O(1) a partir de su índice. No almacena rects — los deriva
//matemáticamente para no consumir memoria proporcional al número de ítems.
class ICollectionLayout {
public:
    virtual ~ICollectionLayout() {}

    //Recalcula las métricas internas (columnas, alturas) en función del
    //ancho del viewport y la fuente actual. Llamar tras resize o cambio de fuente.
    virtual void build(int itemCount, int viewportWidth, Gfont* font) = 0;

    //Tamaño total del contenido virtual (usado por GListView::preferredSize).
    virtual Gsize contentSize(int itemCount) const = 0;

    //Rect de un ítem en coordenadas del contenido — O(1).
    virtual Grect itemRect(int index) const = 0;

    //Rellena [first, last] con el rango de índices que intersecta el damage.
    //Garantía: 0 <= first <= last < itemCount (o first > last si vacío).
    virtual void visibleRange(const Grect& damage, int itemCount,
                              int* first, int* last) const = 0;

    //Índice del ítem en las coordenadas de contenido (x, y). Retorna -1 si
    //el punto no cae sobre ningún ítem.
    virtual int hitTest(int x, int y, int itemCount) const = 0;
};

#endif
