#include "CWindow.h"
#include <CClient/CClient.h>

CWindow::CWindow(int x, int y, int width, int height)
    : wid(-1), _client(0), _surface(0), _rect(x, y, width, height), _attached(false) {}

CWindow::~CWindow() { detach(); }

void CWindow::attach(CClient* client) {
    _client = client;
    if (!_client) return;
    WindowHandle h = _client->createWindow(_rect);
    if (h.wid < 0) return;
    wid = h.wid;
    setSurface(h.surface);
    //Envia propiedades que la app haya asignado antes del attach.
    if (caption.Lenght())  _client->setCaption(wid, caption.c_str());
    if (iconPath.Lenght()) _client->setIconPath(wid, iconPath.c_str());
    _attached = true;
}

void CWindow::detach() {
    //Orden importante: destruir recurso REMOTO primero (avisa al server),
    //despues liberar recurso LOCAL. Idempotente por el chequeo de _attached.
    if (_attached && _client) {
        _client->destroyWindow(wid);
    }
    wid = -1;
    _attached = false;
    if (_surface) { delete _surface; _surface = 0; }
    _client = 0;
}

void CWindow::show() {
    if (_client && wid > 0) _client->show(wid);
}

void CWindow::setCaption(const char* c) {
    caption = c ? c : "";
    if (_client && wid > 0) _client->setCaption(wid, c);
}

void CWindow::setIconPath(const char* p) {
    iconPath = p ? p : "";
    if (_client && wid > 0) _client->setIconPath(wid, p);
}

void CWindow::setSurface(ISurface* s) {
    if (_surface && _surface != s) delete _surface;
    _surface = s;
}
