#ifndef LISTLAYOUT_H
#define LISTLAYOUT_H
#include "icollectionlayout.h"

//Layout de lista: una fila por ítem, alto fijo, ancho = viewport completo.
//Usado por vmList y vmDetails.
class ListLayout : public ICollectionLayout {
public:
    ListLayout(int rowHeight, int viewportWidth = 0);

    void  build        (int itemCount, int viewportWidth, Gfont* font) override;
    Gsize contentSize  (int itemCount) const override;
    Grect itemRect     (int index)     const override;
    void  visibleRange (const Grect& damage, int itemCount,
                        int* first, int* last)    const override;
    int   hitTest      (int x, int y, int itemCount) const override;

    int rowHeight() const { return _rowHeight; }

private:
    int _rowHeight;
    int _viewportWidth;
};

#endif
