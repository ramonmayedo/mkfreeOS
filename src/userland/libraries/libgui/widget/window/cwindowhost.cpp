#include "cwindowhost.h"
#include <ClientObjects/CWindow.h>
#include <CClient/CClient.h>
#include "../basics/isurface.h"
#include "../basics/canvasPainter.h"

CWindowHost::CWindowHost(CWindow* window)
    : _window(window) {}

CWindowHost::~CWindowHost() { delete _canvas; }

void CWindowHost::invalidateHost(const Grect& rootRect) {
    ISurface* s = _window->surface();
    if (!s) return;
    Grect r = rootRect;
    s->invalidate(r);
}

GcanvasPainter* CWindowHost::acquireCanvas() {
    ISurface* s = _window->surface();
    if (!s) return nullptr;
    if (!_canvas) _canvas = new GcanvasPainter(s);
    else          _canvas->reset(s);
    return _canvas;
}

void CWindowHost::releaseCanvas(GcanvasPainter* /*c*/) {
    // no-op: _canvas reutilizado en el próximo frame
}

void CWindowHost::present() {
    ISurface* s = _window->surface();
    if (s) s->present();
}

Grect CWindowHost::hostRect() const {
    ISurface* s = _window->surface();
    if (!s) return Grect(0, 0, 0, 0);
    return Grect(0, 0, s->width(), s->height());
}

void CWindowHost::wake() {
    CClient* c = _window->client();
    if (c) c->wake(_window->wid);
}

void CWindowHost::setClipboardText(const char* text, int len) {
    CClient* c = _window->client();
    if (c) c->clipboardSetText(_window->wid, text, len);
}

int CWindowHost::getClipboardText(char* outBuf, int maxLen) {
    CClient* c = _window->client();
    return c ? c->clipboardGetText(_window->wid, outBuf, maxLen) : 0;
}
