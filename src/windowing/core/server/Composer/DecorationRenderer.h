#ifndef DECORATIONRENDERER_H
#define DECORATIONRENDERER_H

#include <basics/grect.h>
#include <basics/gpadding.h>
#include "../Services/interface/IServerWindowDecoration.h"

class GcanvasPainter;
class GgraphicsBitmap;
class IDecorationTheme;
class IDecorationMetrics;
class IWindowShape;
class RectWindowShape;
class RoundWindowShape;

//Hit-test result: qué elemento de la decoración fue tocado.
enum DecoHitAction {
    DH_NONE,
    DH_TITLE_DRAG,   //zona libre del título → drag ventana
    DH_CLOSE,
    DH_MAXIMIZE,     //toggle normal↔max (renderer no distingue restore)
    DH_MINIMIZE
};

//Motor genérico de decoración. No posee recursos visuales: los pide al
//tema (IDecorationTheme) y calcula la geometría con las métricas
//(IDecorationMetrics). paint() nunca muta los bitmaps del tema.
//También es dueño de las shapes (`IWindowShape`) del tema — provee la
//shape "normal" (rounded) y la de fallback (rectangular, para maximizadas).
//Sfrisondas al composer via `windowShape()` / `rectShape()`.
class DecorationRenderer {
public:
    DecorationRenderer(IDecorationTheme* theme, IDecorationMetrics* metrics);
    ~DecorationRenderer();

    //Pinta title bar completa sobre dst.
    void paint(GcanvasPainter* dst, IServerWindowDecoration* info);

    //Delegación al tema — permite que callers externos obtengan iconos sin
    //conocer IDecorationTheme directamente.
    GgraphicsBitmap* getIcon(const char* path);

    //Hit-test en coords LOCALES a la ventana (0..frameWidth, 0..titleHeight).
    DecoHitAction hitTest(IServerWindowDecoration* info, Gpoint localPoint);

    //Shape de la ventana según el tema (rounded corners con el radio del
    //metric). Owned. Se inyecta a cada Window al crearse.
    IWindowShape* windowShape();
    //Shape rectangular (identidad). Owned. Usado por Window cuando está
    //maximizada — sin cortes en las esquinas.
    IWindowShape* rectShape();

    //Atajo — lee metrics()->title().height. Fuente única de la altura de
    //la barra de titulo. Se usa desde Window, WindowService, WindowServer
    //y WindowComposer para reemplazar el viejo `Window::DECORATION_HEIGHT`.
    int titleHeight() const;

    //Extension total que la decoracion anade al client area (left, top,
    //right, bottom). Passthrough al metrics. El server usa esto para
    //ampliar el screenRect y para restar al reportar client area — asi
    //cambios de tema no requieren tocar server ni compositor.
    Gpadding contentInsets() const;

private:
    //Cuenta fija hoy — 3 botones (close/max/min). Si mañana un tema quiere
    //otro conjunto, se sube al metrics como `int buttonCount() const`.
    static const int BUTTON_COUNT = 3;

    Grect hitRectAt   (int frameWidth, int indexFromRight) const;
    int   clusterOuterWidth() const;

    Grect closeRect (int frameWidth) const;
    Grect maxRect   (int frameWidth) const;
    Grect minRect   (int frameWidth) const;
    Grect titleRect (int frameWidth) const;

    IDecorationTheme*   _theme;
    IDecorationMetrics* _metrics;
    RoundWindowShape*   _roundShape;
    RectWindowShape*    _rectShape;
};

#endif
