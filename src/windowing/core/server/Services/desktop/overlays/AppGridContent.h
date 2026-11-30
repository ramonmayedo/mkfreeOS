#ifndef APPGRIDCONTENT_H
#define APPGRIDCONTENT_H
#include "../../../OverlayManager/OverlayContent.h"

//Content del AppLauncherOverlay: grid de celdas app (icon + label). El overlay
//se encarga del chrome via decorator; este content solo pinta las celdas y
//expone hit-test para el sub-routing de click.
class AppGridContent : public OverlayContent {
public:
    AppGridContent();

    void paint(GcanvasPainter *painter, Grect contentRect) override;

    //Hit-test contra las celdas cacheadas en el último paint(). Coord = overlay-local
    //(el mismo espacio que le llega al Overlay::onClickDown). Retorna índice de la
    //app en el AppRegistry o -1 si no cae en ninguna celda.
    int hitTestCell(Gpoint localOverlay);

    //Tamaño sugerido del overlay para `appCount` apps. Útil para que el caller
    //dimensione el rect antes de instanciar el overlay.
    static void suggestedSize(int appCount, int &widthOut, int &heightOut);

    static const int CELL_W = 100;
    static const int CELL_H = 100;
    static const int COLS   = 4;

private:
    static const int MAX_CELLS = 64;
    Grect _cellRects[MAX_CELLS];   //cache — poblado en cada paint()
    int   _cellCount;

    void _paintCell(GcanvasPainter *painter, Grect cellRect, int appIndex);
};

#endif
