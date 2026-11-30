#include "Overlay.h"
#include "OverlayContent.h"
#include "OverlayDecorator.h"

Overlay::Overlay(Grect rect, OverlayContent *content, OverlayDecorator *decorator)
    : Frame(rect) {
    frameType  = ftOverlay;
    _content   = content;
    _decorator = decorator;
    _opacity   = 220;   //default semi-transparente (~86%). Overrideable via setOpacity.
    _modal     = false; //overlays no-modales por default (hover previews, tooltips).
    refresh();
}

Overlay::~Overlay() {
    //Cleanup del leak: Frame::~Frame no libera painter para bitmaps locales.
    //Como los overlays se crean/destruyen repetidamente, hay que liberar
    //explícitamente canvas + painter aquí. Mismo patrón que usaba
    //ToolPreviewPopup en iter 1.
    delete _content;
    delete _decorator;
    if (painter) {
        if (painter->canvas) delete painter->canvas;
        delete painter;
        painter = 0;
    }
}

void Overlay::refresh() {
    if (!painter) return;
    Grect contentRect(0, 0, 0, 0);
    if (_decorator) _decorator->paint(painter, frameRect, contentRect);
    if (_content)   _content->paint(painter, contentRect);
}
