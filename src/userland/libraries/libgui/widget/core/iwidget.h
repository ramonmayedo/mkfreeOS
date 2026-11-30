#ifndef IWIDGET_H
#define IWIDGET_H
#include "../basics/grect.h"
#include "../basics/gsize.h"
#include "../basics/list.h"
#include "paintcontext.h"   //struct PaintContext (usado en dispatchPaint)

//Codigos abstractos que consume dispatchMouse/dispatchKey. WidgetRoot los
//deriva de los kinds del wire (EVENT_CLICK_*/MOUSE_MOVE/KEY_*).
//Los widgets NO conocen el enum del windowserver.
enum eWidgetInputCmd {
    kWiMouseDown  = 1,
    kWiMouseUp    = 2,
    kWiMouseMove  = 3,
    kWiKeyDown    = 4,
    kWiKeyUp      = 5,
    kWiMouseEnter = 6,   //cursor entra al widget — WidgetRoot lo genera en EVENT_MOUSE_MOVE
    kWiMouseLeave = 7,   //cursor sale del widget
    kWiMouseWheel = 8,   //x = delta (positivo = arriba); y sin uso
};

//Contrato polimorfico del nodo del arbol de widgets. Todo lo que vive
//en el arbol implementa IWidget; asi contenedores y dispatchers hablan
//el mismo lenguaje sin conocer la impl base concreta (GWidget).
//
//Coordenadas: bounds() y setBounds() son SIEMPRE locales al padre.
//La conversion a coords del root la hace GWidget::mapToRoot.
//
//dispatch*(): entry-points que llama el WidgetRoot al recibir input o
//pedir un repaint. Retornan true si el widget consumio el evento (no
//seguir bubbling / no seguir hit-testing).
class IWidget {
public:
    virtual ~IWidget() {}

    virtual Grect bounds()     const                = 0;
    virtual Grect clientRect() const                = 0;
    virtual void  setBounds(const Grect& b)         = 0;

    //Tamano deseado por el widget. Los layouts lo usan para decidir
    //cuanto espacio darle. Widgets leaf (Button, Label) lo overriden
    //segun su contenido (ej. Button = texto+padding). Containers con
    //layout delegan al layout (que suma/max sus children).
    //CONTRATO: nunca modifica bounds ni estado del widget. Solo lee.
    //Llamar setBounds/invalidate desde aqui crearia loop via
    //setBounds → doLayout → preferredSize.
    virtual Gsize preferredSize() const             = 0;

    //Peso relativo del widget al distribuir espacio sobrante en un
    //layout de stack (VBox/HBox). 0 = tamano fijo (usa preferredSize).
    //>0 = "toma parte proporcional del remaining". Patron canonico:
    //   toolbar(0) + editor(1) + statusbar(0)
    //El editor absorbe todo el resize vertical de la ventana.
    virtual int   stretchFactor() const             = 0;

    virtual IWidget* parent() const                  = 0;
    //Convencion: setParent SOLO lo invoca el framework via addChild /
    //removeChild — mantiene consistencia con la _children del parent.
    //Un app que llame w->setParent(otro) directo corrompe el arbol (el
    //padre viejo aun lo tiene en su lista).
    virtual void     setParent(IWidget* p)          = 0;

    virtual const Clist<IWidget*>&  children() const = 0;
    virtual void addChild   (IWidget* w)             = 0;
    virtual void removeChild(IWidget* w)             = 0;

    virtual bool visible()  const                    = 0;
    virtual void setVisible(bool v)                  = 0;
    virtual bool enabled()  const                    = 0;
    virtual void setEnabled(bool v)                  = 0;
    virtual bool hasFocus() const                    = 0;

    //True si el widget acepta foco de teclado (Button, TextBox, ...).
    //Default (en GWidget) = false. Widgets interactivos overriden a true.
    //WidgetRoot::setFocus valida esto — pasarle un widget con canFocus
    //== false es no-op silencioso.
    virtual bool canFocus() const                    = 0;

    //Widget con foco del arbol al que pertenece este nodo. Solo la raiz
    //(WidgetRoot) mantiene estado real; los demas delegan al parent.
    //nullptr = nadie tiene foco (o el nodo no esta attached).
    virtual IWidget* focusedWidget() const           = 0;

    //Asigna foco al widget indicado. Default no-op: solo WidgetRoot tiene
    //estado real; nodos intermedios lo ignoran silenciosamente. Llamar
    //via root()->setFocus(target) — no sobre un nodo arbitrario del arbol.
    virtual void setFocus(IWidget* w) { (void)w; }

    //Notificaciones de foco disparadas por FocusManager::setFocus().
    //Default no-op — las subclases interactivas (Button, TextBox) overriden
    //para actualizar estado visual (redraw) o iniciar cursor/caret.
    virtual void onFocus() {}
    virtual void onBlur()  {}

    virtual void invalidate()                        = 0;
    virtual void invalidate(const Grect& localRect)  = 0;

    //Despierta el main loop del cliente cuando algun mutador se llamo desde
    //otro thread (tipico: LocalTimerService en un pthread). Default no-op:
    //solo WidgetRoot lo implementa (via IWidgetHost::wake → csWake al server).
    //GWidget::invalidate lo llama al final — si estamos en el main thread es
    //un round-trip vacio inocuo; si estamos en otro thread despierta el recv.
    virtual void wake() {}

    //Clipboard. Un widget llama root()->setClipboardText/getClipboardText
    //sin conocer el host. Defaults no-op — solo WidgetRoot lo implementa
    //(delega en IWidgetHost::setClipboardText/getClipboardText).
    virtual void setClipboardText(const char* text, int len) {
        (void) text; (void) len;
    }
    virtual int  getClipboardText(char* outBuf, int maxLen) {
        (void) outBuf; (void) maxLen;
        return 0;
    }

    //Recursivo, top-most no consumido. Widgets con region no-rectangular
    //(circulos, poligonos) pueden override para reportar hit real.
    virtual IWidget* hitTest(int x, int y)           = 0;

    virtual bool dispatchPaint(PaintContext& ctx)     = 0;
    virtual bool dispatchMouse(int cmd, int x, int y) = 0;
    virtual bool dispatchKey  (int cmd, int key)      = 0;
    //Rich key event con keycode fisico + modifiers + codepoint traducido.
    //WidgetRoot lo llama en vez de dispatchKey. Default en GWidget delega
    //a onKeyEvent y, si no consume, cae al dispatchKey legacy — retrocompat.
    virtual bool dispatchKeyEvent(int cmd, unsigned int keycode,
                                  unsigned int modifiers,
                                  unsigned int codepoint) = 0;

    //Debug: numero de veces que este widget se ha pintado (via dispatchPaint).
    //Default 0 para permitir implementadores triviales / mocks; GWidget
    //mantiene el contador real. Consumido por WidgetRoot::dumpTree.
    virtual unsigned int paintCount() const { return 0; }
};

#endif
