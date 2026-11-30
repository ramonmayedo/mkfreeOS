#include "AppGridContent.h"
#include "AppRegistry.h"
#include "../../WindowServer.h"
#include "../../../Composer/Composer.h"
#include "../../../Composer/DecorationRenderer.h"
#include <basics/canvasPainter.h>
#include <basics/font.h>
#include <basics/gbitmap.h>

extern WindowServer *windowServer;

AppGridContent::AppGridContent() {
    _cellCount = 0;
}

void AppGridContent::suggestedSize(int appCount, int &widthOut, int &heightOut) {
    if (appCount <= 0) appCount = 1;
    int rows = (appCount + COLS - 1) / COLS;
    int cols = appCount < COLS ? appCount : COLS;
    widthOut  = cols * CELL_W;
    heightOut = rows * CELL_H;
}

void AppGridContent::paint(GcanvasPainter *painter, Grect contentRect) {
    if (!painter) return;
    int n = AppRegistry::instance().count();
    if (n > MAX_CELLS) n = MAX_CELLS;
    _cellCount = n;

    for (int i = 0; i < n; i++) {
        int col = i % COLS;
        int row = i / COLS;
        Grect cell(contentRect.x() + col * CELL_W,
                   contentRect.y() + row * CELL_H,
                   CELL_W, CELL_H);
        _cellRects[i] = cell;
        _paintCell(painter, cell, i);
    }
}

void AppGridContent::_paintCell(GcanvasPainter *painter, Grect cellRect, int appIndex) {
    const AppEntry &entry = AppRegistry::instance().get(appIndex);

    //Área del icono: cuadrado 48×48 centrado horizontalmente, sobre el label.
    const int ICON_SIZE = 48;
    const int LABEL_H   = 18;
    Grect iconRect(cellRect.x() + (cellRect.width() - ICON_SIZE) / 2,
                   cellRect.y() + 8,
                   ICON_SIZE, ICON_SIZE);
    Grect labelRect(cellRect.x(),
                    iconRect.y() + iconRect.height() + 4,
                    cellRect.width(), LABEL_H);

    //Icon (null-safe con placeholder gris). const_cast por el mismo motivo
    //que el label en drawText de abajo: string::c_str() no es const.
    GgraphicsBitmap *ico = windowServer->composer->decoration()->getIcon(
        const_cast<string &>(entry.iconPath).c_str());
    if (ico) {
        Grect draw(iconRect.x(), iconRect.y(), ico->width(), ico->height());
        //Centrar el bitmap si es más chico que el slot.
        draw.alignCenter(iconRect);
        painter->drawBitmapAlpha(ico, draw, 0, 0);
    } else {
        painter->drawRect(iconRect, 0x00505050);
    }

    //Label centrado en la strip inferior.
    Gfont *font = new Gfont();
    painter->drawText(labelRect, 2, font,
                      const_cast<string &>(entry.label).c_str(),
                      0x00ffffff, talignCenter);
    delete font;
}

int AppGridContent::hitTestCell(Gpoint localOverlay) {
    //localOverlay está en el espacio del overlay (0..width, 0..height); los
    //_cellRects se guardaron en el mismo espacio (el painter le pasa el
    //contentRect que ya está en overlay-local). Match directo.
    for (int i = 0; i < _cellCount; i++) {
        if (_cellRects[i].contains(localOverlay)) return i;
    }
    return -1;
}
