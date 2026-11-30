#ifndef OVERLAY_H
#define OVERLAY_H
#include "../Services/Frame.h"

class OverlayContent;
class OverlayDecorator;

//Base para superficies temporales gestionadas por OverlayManager: previews de
//ventanas, tooltips, notificaciones. Un Overlay es un Frame local (bitmap
//propio, no SHM) con frameType=ftOverlay — el compositor lo dispatchea a
//OverlayComposer.
//
//Composición strategy: cada Overlay se instancia con un OverlayContent y un
//OverlayDecorator, ambos owned. refresh() coordina el orden (decorator → content).
class Overlay : public Frame {
public:
    //Toma ownership de content + decorator. Ambos delete en el dtor.
    Overlay(Grect rect, OverlayContent *content, OverlayDecorator *decorator);
    ~Overlay();

    //Repinta bg (decorator) + contenido (content). Idempotente. Se llama en
    //el ctor (paint inicial), desde OverlayManager::reposition y desde el hook
    //de live-refresh (MainToolBar::onSourceInvalidated).
    void refresh();

    OverlayContent   *content()   const { return _content; }
    OverlayDecorator *decorator() const { return _decorator; }

    //Opacity global del overlay (0-255). Composer::buildFrame la lee via
    //Frame::frameOpacity() para setear renderMode=wrAlpha si <255. Default
    //220 = ~86% opaco, valor estándar para popovers modernos.
    int  opacity() const              { return _opacity; }
    void setOpacity(int op)           { _opacity = op; }
    int  frameOpacity() const override { return _opacity; }

    //Input opcional. Default no-op — subclases interactivas overridean.
    //`local` viene ya trasladado a overlay-local coords (0..width, 0..height)
    //por dispatchMouse — la subclase no maneja el offset.
    virtual void onClickDown(Gpoint local) { (void) local; }

    //Callback pre-delete: `OverlayManager::hide` lo invoca ANTES del delete
    //final. Subclases lo usan para nullificar aliases externos (ej.
    //MainToolBar::_launcher = 0). Default no-op.
    virtual void onDismiss() {}

    //Modal = se cierra al click-outside. Hover preview NO es modal (invariante);
    //launcher SÍ. Discrimina el behavior de OverlayManager::dismissAllModal.
    bool isModal() const  { return _modal; }
    void setModal(bool m) { _modal = m; }

protected:
    OverlayContent   *_content;
    OverlayDecorator *_decorator;
    int               _opacity;
    bool              _modal;
};

#endif
