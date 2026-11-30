#ifndef WINDOWTHUMBNAILCONTENT_H
#define WINDOWTHUMBNAILCONTENT_H
#include "../../../OverlayManager/OverlayContent.h"

class Window;

//Contenido específico del preview de ventana: downscale del SHM del target
//(nearest-neighbor) + caption debajo. Layout dentro del contentRect otorgado
//por el decorator: thumbnail en la parte superior, título en un strip inferior
//de altura fija.
class WindowThumbnailContent : public OverlayContent {
public:
    WindowThumbnailContent(Window *target);
    void paint(GcanvasPainter *painter, Grect contentRect) override;

    int targetId() const;

private:
    Window *_target;   //raw ptr; el WindowPreviewOverlay se destruye antes que el Window (via MainToolBar cleanup)
    static const int TITLE_STRIP_H = 22;

    void _downscale(GcanvasPainter *painter, Grect dst,
                    const int *src, int srcW, int srcH, int srcStride);
};

#endif
