#ifndef ICONLAYOUT_H
#define ICONLAYOUT_H
#include "icollectionlayout.h"

//Layout de iconos: grid de celdas cuadradas de tamaño fijo.
//Usado por vmIcons; vmTiles puede instanciarlo con cellHeight mayor.
class IconLayout : public ICollectionLayout {
public:
    IconLayout(int cellWidth, int cellHeight, int viewportWidth = 0);

    void  build        (int itemCount, int viewportWidth, Gfont* font) override;
    Gsize contentSize  (int itemCount) const override;
    Grect itemRect     (int index)     const override;
    void  visibleRange (const Grect& damage, int itemCount,
                        int* first, int* last)    const override;
    int   hitTest      (int x, int y, int itemCount) const override;

    int cellWidth()  const { return _cellWidth;  }
    int cellHeight() const { return _cellHeight; }
    int cols()       const { return _cols;       }

private:
    int _cellWidth;
    int _cellHeight;
    int _viewportWidth;
    int _cols;
};

#endif
