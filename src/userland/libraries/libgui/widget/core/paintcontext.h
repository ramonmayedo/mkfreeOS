#ifndef PAINTCONTEXT_H
#define PAINTCONTEXT_H
#include "../basics/grect.h"

class GcanvasPainter;
class Theme;

//Estado del pass de pintado. Se pasa por referencia al dispatch para
//que subclases lean lo que necesiten (canvas, damage local, theme
//actual, y en el futuro opacity/transform stack) sin cambiar firmas.
//
//NOTA sobre offset absoluto: NO se duplica aqui. El canvas mantiene
//el offset acumulado en `canvas->pointRect` (publico) — un widget que
//necesite coords absolutas al pintar lo lee de ahi. Duplicar el dato
//invitaria a que ctx.offset y canvas->pointRect se desalineen cuando
//un widget hace push/popOffset temporal.
//Estado visual del widget en el momento del pintado. Lo calcula el widget
//en onPaint (o en GControl::computeState) antes de llamar al renderer.
//El renderer solo lee este campo — no interroga al widget directamente.
enum WidgetState {
    wstNone     = 0,
    wstHover    = 1 << 0,   // 1
    wstPressed  = 1 << 1,   // 2
    wstFocused  = 1 << 2,   // 4
    wstDisabled = 1 << 3,   // 8
};

struct PaintContext {
    GcanvasPainter* canvas;
    Grect           damage;       //en coords locales al widget que recibe
    //const: los widgets LEEN el tema durante paint, nunca lo mutan.
    //Nunca null en el flow real — WidgetRoot::repaint garantiza fallback
    //a Theme::defaultTheme() si nadie asigno uno.
    const Theme*    theme;
    //Campos rellenados por GWidget::dispatchPaint para cada widget:
    Grect           widgetRect;   //bounds completos en coords locales (0,0,w,h)
    int             widgetState;  //bitmask de flags WidgetState
    int             dpi;          //densidad de pantalla; default 96
};

#endif
