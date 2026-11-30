#include "AppLauncherOverlay.h"
#include "AppGridContent.h"
#include "AppRegistry.h"
#include "DefaultOverlayDecorator.h"
#include "../MainToolBar.h"
#include "../../WindowServer.h"
#include "../../interface/IApplicationLauncher.h"
#include "../../../OverlayManager/OverlayManager.h"

//Trace del launch path — inactivo por default.
//#define MKF_TRACE_LAUNCH 1
#ifdef MKF_TRACE_LAUNCH
#include <conio.h>
#endif

extern WindowServer *windowServer;

AppLauncherOverlay::AppLauncherOverlay(Grect rect)
    : Overlay(rect,
              new AppGridContent(),
              new DefaultOverlayDecorator()) {
    _grid = (AppGridContent *) _content;
    setModal(true);            //cierre al click-outside
    setOpacity(240);           //~94% opaco — legibilidad de labels sobre el blend
    refresh();                 //re-paint con el nuevo opacity (el ctor de Overlay hizo un refresh con opacity default)
}

void AppLauncherOverlay::onClickDown(Gpoint local) {
    int idx = _grid->hitTestCell(local);
#ifdef MKF_TRACE_LAUNCH
    klog("[LAUNCH] onClickDown idx", idx);
#endif
    if (idx < 0) return;   //click en el padding — no-op

    const AppEntry &entry = AppRegistry::instance().get(idx);
    //Lanzar la app. `launch` toma char** para argv; sin args = null OK
    //(mismo patrón que WindowServer::onActivate para debugviewer/fileExplorer).
    char **argv = 0;
#ifdef MKF_TRACE_LAUNCH
    klog("[LAUNCH] pre-launch", 0);
#endif
    windowServer->launcher()->launch(const_cast<string&>(entry.elfPath).c_str(), argv);
#ifdef MKF_TRACE_LAUNCH
    klog("[LAUNCH] post-launch pre-hide", 0);
#endif

    //Auto-ocultar tras seleccionar. OverlayManager::hide invoca onDismiss()
    //(que nullea el alias en MainToolBar) y luego delete.
    windowServer->overlayManager->hide(this);
#ifdef MKF_TRACE_LAUNCH
    klog("[LAUNCH] overlay hidden", 0);
#endif
}

void AppLauncherOverlay::onDismiss() {
    //Se llama justo antes del delete final. MainToolBar mantiene un alias raw
    //(`_launcher`); si no lo nulleamos aquí, un futuro _toggleLauncher()
    //derefenciaría memoria liberada.
    MainToolBar *tb = windowServer->toolBar();
    if (tb) tb->onLauncherDismissed();
}
