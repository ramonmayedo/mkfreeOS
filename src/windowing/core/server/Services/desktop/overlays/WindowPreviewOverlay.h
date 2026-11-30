#ifndef WINDOWPREVIEWOVERLAY_H
#define WINDOWPREVIEWOVERLAY_H
#include "../../../OverlayManager/Overlay.h"

class Window;
class WindowThumbnailContent;

//Overlay concreto: preview de ventana mostrado desde MainToolBar al hovear un
//ToolButton. Factory-like: instancia content (thumbnail + caption) + decorator
//(bg + borde) y los pasa al ctor base de Overlay.
class WindowPreviewOverlay : public Overlay {
public:
    WindowPreviewOverlay(Grect rect, Window *target);

    //Wid del target — permite al caller (MainToolBar) chequear si el preview
    //corresponde a una ventana dada (p.ej. al recibir WindowClosed). Delegado
    //al content para no duplicar estado.
    int targetId() const;

private:
    //Cache del content casteado — evita el downcast en targetId(). Ownership
    //vive en la base (Overlay::_content), aquí solo aliaseamos.
    WindowThumbnailContent *_thumbContent;
};

#endif
