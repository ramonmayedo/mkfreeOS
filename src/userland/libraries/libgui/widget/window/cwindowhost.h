#ifndef CWINDOWHOST_H
#define CWINDOWHOST_H
#include "iwidgethost.h"
#include "../basics/canvasPainter.h"

class CWindow;

//Adapta un CWindow (handle client-side de ventana) a IWidgetHost. Vive
//en widget/ porque es glue del toolkit — client/ no debe conocer
//widgets. acquireCanvas() pasa la ISurface de la ventana directamente
//al GcanvasPainter; no se necesita wrapper.
class CWindowHost : public IWidgetHost {
public:
    CWindowHost(CWindow* window);
    virtual ~CWindowHost();

    void            invalidateHost(const Grect& rootRect) override;
    GcanvasPainter* acquireCanvas() override;
    void            releaseCanvas(GcanvasPainter* c) override;
    void            present() override;
    Grect           hostRect() const override;
    void            wake() override;
    void            setClipboardText(const char* text, int len) override;
    int             getClipboardText(char* outBuf, int maxLen) override;

private:
    CWindow*        _window;
    GcanvasPainter* _canvas = nullptr;
};

#endif
