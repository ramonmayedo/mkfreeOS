#include "WindowPreviewOverlay.h"
#include "WindowThumbnailContent.h"
#include "DefaultOverlayDecorator.h"

//El ctor de Overlay llama refresh() al final — content + decorator ya deben
//estar seteados en ese momento. Como Overlay los toma por ptr y los guarda en
//sus fields, el orden de evaluación de argumentos NO es relevante aquí.
WindowPreviewOverlay::WindowPreviewOverlay(Grect rect, Window *target)
    : Overlay(rect,
              new WindowThumbnailContent(target),
              new DefaultOverlayDecorator()) {
    //Cache del content casteado — Overlay::_content es OverlayContent* base.
    _thumbContent = (WindowThumbnailContent *) _content;
}

int WindowPreviewOverlay::targetId() const {
    return _thumbContent ? _thumbContent->targetId() : 0;
}
