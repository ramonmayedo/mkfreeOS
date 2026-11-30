#ifndef IWIDGETHOST_H
#define IWIDGETHOST_H
#include "../basics/grect.h"

class GcanvasPainter;

//Sink upstream de un WidgetRoot. Aisla al toolkit del transporte a la
//ventana real (CWindow, offscreen buffer para tests, ...). Un
//WidgetRoot guarda un IWidgetHost* y jamas ve CWindow directo.
//
//Flow tipico de un frame:
//   canvas = host->acquireCanvas();
//   root->dispatchPaint(canvas, damage);
//   host->releaseCanvas(canvas);
//   host->invalidateHost(damage);
//   host->present();
class IWidgetHost {
public:
    virtual ~IWidgetHost() {}

    //Marca danada una region en coords del root (0,0 = top-left del
    //area cliente). El host acumula; present() la pushea al server.
    virtual void invalidateHost(const Grect& rootRect) = 0;

    //Fabrica un canvas atado a la surface actual. Ownership del canvas
    //queda con el caller hasta que llame releaseCanvas.
    virtual GcanvasPainter* acquireCanvas()            = 0;
    virtual void            releaseCanvas(GcanvasPainter* c) = 0;

    //Pushea al server las invalidaciones acumuladas. Idempotente.
    virtual void present()                             = 0;

    //Geometria de la surface (usada por WidgetRoot::setBounds inicial y
    //cuando el server envia EVENT_RESIZE_REQUEST con nuevo tamano).
    virtual Grect hostRect() const                     = 0;

    //Despierta el main loop del cliente. Default no-op — no todos los
    //hosts tienen loop (ej. tests offscreen). CWindowHost lo implementa
    //enviando csWake al server para desbloquear el recv().
    virtual void wake() {}

    //Clipboard ownership — CWindowHost delega en CClient. Defaults no-op.
    virtual void setClipboardText(const char* text, int len) {
        (void) text; (void) len;
    }
    virtual int  getClipboardText(char* outBuf, int maxLen) {
        (void) outBuf; (void) maxLen;
        return 0;
    }
};

#endif
