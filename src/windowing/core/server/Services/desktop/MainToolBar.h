#ifndef MAINTOOLBAR_H
#define MAINTOOLBAR_H
#include "../windows/Window.h"
#include "ToolApp.h"
#include "Menu.h"
#include "../interface/IWindowEventListener.h"

class WindowPreviewOverlay;
class AppLauncherOverlay;

class MainToolBar : public Frame, public IWindowEventListener {

public:
    MainToolBar(Grect rect);
    void addApp(int wid, GgraphicsBitmap *bitmap);
    void activeApp(int wid);
    void closeApp(int wid);
    void changeIcoApp(int wid, GgraphicsBitmap *bitmap);
    void deselctApp();
    void repaint();
    ~MainToolBar();
    void onClickDown(Gpoint point);
    //IWindowEventListener — reacciona a activate/minimize/close.
    void onWindowEvent(WindowEvent& ev) override;

    //Hover routing — llamado desde WindowServer::dispatchMouse en cada move
    //cuando el cursor está sobre / fuera del strip del toolbar.
    void onHoverMove(Gpoint point);
    void onHoverLeave();

    //Live refresh — llamado vía WindowEventBus cuando una source pinta.
    //Si el preview está mostrando esa wid, regenera thumbnail e invalida el
    //rect del popup para recomponer alpha sobre el fondo actual.
    void onSourceInvalidated(int wid);

    //Callback del AppLauncherOverlay::onDismiss — el overlay avisa antes de
    //morir. Nulleamos el alias raw para evitar dangling ptr en el próximo
    //toggle. Público sólo por invocación desde onDismiss (thread bajo lock).
    void onLauncherDismissed() { _launcher = 0; }

    //Callback del thread de dwell. Verifica que el hover no haya cambiado
    //(gen match) y muestra el preview. Público solo por acceso desde
    //thread entry function file-scope; NO llamar desde otro punto.
    void dwellCheck(int gen, int wid);
private:
    Grect buttonStart;
    ToolApp *toolApp;
    WindowPreviewOverlay *_preview;   //raw alias — owned por OverlayManager tras show()
    AppLauncherOverlay   *_launcher;  //raw alias — owned por OverlayManager tras show()
    int _hoverGen;                //incrementa en cada change/leave → invalida dwells stale
    int _hoveredWid;              //0 = ninguno hovered
    void _showPreviewFor(int wid);
    void _hidePreview();
    void _scheduleDwell(int wid);
    void _toggleLauncher();
    void _hideLauncher();
    void _paintGridIcon(Grect r);
    //Menu *menuApp;
};

#endif

