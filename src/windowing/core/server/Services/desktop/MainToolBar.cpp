#include "MainToolBar.h"
#include "ToolApp.h"
#include "overlays/WindowPreviewOverlay.h"
#include "overlays/AppLauncherOverlay.h"
#include "overlays/AppGridContent.h"
#include "overlays/AppRegistry.h"
#include "../WindowServer.h"
#include "../../WindowManager/WindowManager.h"
#include "../../OverlayManager/OverlayManager.h"
#include "../interface/ISynchronization.h"
#include "../interface/IMutex.h"
#include <unistd.h>


 extern WindowServer * windowServer;
 extern IMutex* g_stateMutex;

int gwid;
bool active;

//--- Dwell hover thread ------------------------------------------------------
//
//Contexto pasado al thread desacoplado que espera 300ms antes de mostrar el
//preview. Al despertar toma g_stateMutex, verifica que el gen del toolbar
//sigue igual (usuario NO movió a otro botón / salió del toolbar / cerró la
//ventana) y muestra el preview.
namespace {
struct DwellCtx {
    MainToolBar *tb;
    int gen;
    int wid;
};

const int DWELL_MS = 300;

void* dwellThreadEntry(void* arg) {
    DwellCtx* ctx = (DwellCtx*) arg;
    msleep(DWELL_MS);
    g_stateMutex->lock();
    ctx->tb->dwellCheck(ctx->gen, ctx->wid);
    g_stateMutex->unlock();
    delete ctx;
    return 0;
}
} //namespace

void onClickToolButtonDown(ToolButton *sender) {
    if (sender->bid == gwid) {
        if (active) active = false;
        else active = true;
    } else {
        active = true;
        gwid = sender->bid;
    }

    if (active)
        windowServer->windowManager->show(sender->bid);
    else
        windowServer->windowManager->minimize(sender->bid);

}

MainToolBar::MainToolBar(Grect rect) : Frame(rect) {
    painter->backgroundColor(0x00c0c0c0);
    buttonStart = Grect(0, 0, 80, rect.height());
    frameType = ftToolBar;
    buttonStart.alignCenter(frameRect);
    toolApp = new ToolApp(this, Grect(0, 0, buttonStart.x(), rect.height()));
    toolApp->repaint();
    repaint();
    gwid = 0;
    _preview = 0;
    _launcher = 0;
    _hoverGen = 0;
    _hoveredWid = 0;
   /* menuApp = new Menu(Grect(0, 0, 100, 250),this);
    menuApp->addItem("Propiedades", 0, tmItem);
    menuApp->addItem("Estilo", 0, tmItem);
    menuApp->repaint();*/
}

void MainToolBar::onClickDown(Gpoint point) {
    //Click cierra cualquier preview activo (comportamiento estándar de
    //popovers hover).
    _hidePreview();
    ++_hoverGen;
    point -= drawRect.origin();
    if (toolApp->contains(point))
        toolApp->onClickDown(point);
    else if (buttonStart.contains(point))
        _toggleLauncher();
}

void MainToolBar::repaint() {
    painter->drawRect(buttonStart, 0x004f4f4f);
    _paintGridIcon(buttonStart);
}

void MainToolBar::_paintGridIcon(Grect r) {
    //9 puntos blancos (3×3) centrados en r. Puntos de 3×3 con spacing 5.
    const int dotSize = 3;
    const int spacing = 5;
    const int gridSide = 3 * dotSize + 2 * spacing;
    int x0 = r.x() + (r.width()  - gridSide) / 2;
    int y0 = r.y() + (r.height() - gridSide) / 2;
    for (int row = 0; row < 3; row++) {
        for (int col = 0; col < 3; col++) {
            Grect dot(x0 + col * (dotSize + spacing),
                      y0 + row * (dotSize + spacing),
                      dotSize, dotSize);
            painter->drawRect(dot, 0x00e0e0e0);
        }
    }
}

void MainToolBar::addApp(int wid, GgraphicsBitmap *bitmap) {
    ToolButton *toolButton = new ToolButton(Grect(0, 0, 24, 24), bitmap);
    toolButton->bid = wid;
    toolButton->onPressDown = onClickToolButtonDown;
    toolApp->addToolButton(toolButton);
    gwid = wid;
    active = true;
}

void MainToolBar::activeApp(int wid) {
    if (toolApp->bottonSelected) {
        if (toolApp->bottonSelected->bid != wid) {
            toolApp->selectButton(wid);
            gwid = wid;
            active = true;
        }
    } else
        toolApp->selectButton(wid);
}

void MainToolBar::closeApp(int wid) {
    //Si el target del preview cierra, invalidar el preview ANTES de que el
    //Window* muera (el popup guarda un raw ptr al target).
    if (_preview && _preview->targetId() == wid) _hidePreview();
    if (_hoveredWid == wid) { ++_hoverGen; _hoveredWid = 0; }
    toolApp->deleteButton(wid);
}

void MainToolBar::changeIcoApp(int wid, GgraphicsBitmap *bitmap) {
     
}

void MainToolBar::deselctApp() {
    //toolApp->deselectButton();
    active = false;
}

MainToolBar::~MainToolBar() {

}

void MainToolBar::onWindowEvent(WindowEvent& ev) {
    switch (ev.type) {
        case WindowActivated:   activeApp(ev.windowId);          break;
        case WindowMinimized:   deselctApp();                     break;
        case WindowClosed:      closeApp(ev.windowId);            break;
        case WindowInvalidated: onSourceInvalidated(ev.windowId); break;
        default: break;   //Created/Moved/Resized: ignorados por ahora
    }
}

void MainToolBar::onSourceInvalidated(int wid) {
    if (!_preview) return;
    if (_preview->targetId() != wid) return;
    //Regenera thumbnail leyendo el SHM actual del target + fuerza recompose
    //del rect del popup (necesario para que alpha se rearme sobre el fondo
    //fresco). invalidateRegion(Grect) NO dispara _notifyFrameDamaged →
    //cero risk de loop.
    _preview->refresh();
    windowServer->composer->invalidateRegion(_preview->drawRect);
}

//--- Hover / preview ---------------------------------------------------------

void MainToolBar::onHoverMove(Gpoint point) {
    //Coord local al toolbar; ToolApp.hitTestButton espera coords locales al toolApp
    //pero como toolApp está en (0,0) dentro del toolbar es lo mismo.
    Gpoint local = point - drawRect.origin();
    ToolButton *b = toolApp->hitTestButton(local);
    int wid = b ? b->bid : 0;
    if (wid == _hoveredWid) return;   //mismo botón (o mismo "ninguno")

    //Cambió el hovered: invalidar dwell viejo + ocultar preview vigente.
    ++_hoverGen;
    _hoveredWid = wid;
    toolApp->setHovered(b);
    _hidePreview();
    //No arrancar dwell si el launcher está visible — evita que el preview
    //aparezca encima del launcher (sería tapado y confunde).
    if (wid != 0 && !_launcher) _scheduleDwell(wid);
}

void MainToolBar::onHoverLeave() {
    if (_hoveredWid == 0 && !_preview) return;
    ++_hoverGen;
    _hoveredWid = 0;
    toolApp->setHovered(0);
    _hidePreview();
}

void MainToolBar::_scheduleDwell(int wid) {
    DwellCtx *ctx = new DwellCtx{this, _hoverGen, wid};
    windowServer->sync->spawnDetached(dwellThreadEntry, ctx);
}

void MainToolBar::dwellCheck(int gen, int wid) {
    //Ya bajo g_stateMutex (tomado por dwellThreadEntry).
    if (gen != _hoverGen) return;      //hover cambió mientras dormíamos
    if (wid != _hoveredWid) return;    //defensivo — implica gen mismatch
    if (_preview) return;              //ya visible (no debería pasar por _hidePreview arriba)
    _showPreviewFor(wid);
}

void MainToolBar::_showPreviewFor(int wid) {
    Window *target = windowServer->windowManager->findById(wid);
    if (!target) return;

    //Encontrar el ToolButton para calcular X del popup. Estamos bajo lock.
    ToolButton *b = toolApp->hovered();
    if (!b || b->bid != wid) return;

    const int popupW = 220;
    const int popupH = 150;
    const int gap    = 6;    //margen entre popup y toolbar
    //Absolute button center X = mainToolBar.drawRect.x() + b->x() + b->w()/2.
    int screenW = 800;   //resolución fija actual (composer->changeResolution(800,600))
    int btnCenterX = drawRect.x() + b->x() + b->width() / 2;
    int px = btnCenterX - popupW / 2;
    if (px < 4) px = 4;
    if (px + popupW > screenW - 4) px = screenW - 4 - popupW;
    int py = drawRect.y() - popupH - gap;
    if (py < 4) py = 4;

    Grect popupRect(px, py, popupW, popupH);
    _preview = new WindowPreviewOverlay(popupRect, target);
    windowServer->overlayManager->show(_preview, popupRect);
}

void MainToolBar::_hidePreview() {
    if (!_preview) return;
    //OverlayManager owna al Overlay tras show(); hide() hace remove + delete.
    windowServer->overlayManager->hide(_preview);
    _preview = 0;
}

void MainToolBar::_toggleLauncher() {
    if (_launcher) { _hideLauncher(); return; }

    //Sizing basado en la cantidad de apps registradas.
    int contentW, contentH;
    AppGridContent::suggestedSize(AppRegistry::instance().count(), contentW, contentH);

    //Padding = margen del DefaultOverlayDecorator (6px) * 2 lados.
    const int decoPad = 12;
    int popupW = contentW + decoPad;
    int popupH = contentH + decoPad;

    //Centrado horizontalmente en la pantalla, sobre el toolbar con gap.
    const int screenW = 800;
    const int gap = 6;
    int px = (screenW - popupW) / 2;
    if (px < 4) px = 4;
    int py = drawRect.y() - popupH - gap;
    if (py < 4) py = 4;

    Grect popupRect(px, py, popupW, popupH);
    _launcher = new AppLauncherOverlay(popupRect);
    windowServer->overlayManager->show(_launcher, popupRect);
}

void MainToolBar::_hideLauncher() {
    if (!_launcher) return;
    windowServer->overlayManager->hide(_launcher);
    _launcher = 0;
}