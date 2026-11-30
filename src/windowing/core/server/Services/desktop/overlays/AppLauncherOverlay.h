#ifndef APPLAUNCHEROVERLAY_H
#define APPLAUNCHEROVERLAY_H
#include "../../../OverlayManager/Overlay.h"

class AppGridContent;

//Overlay concreto: launcher tipo mobile con grid de apps. Aparece al click en
//el centro del MainToolBar. Modal → se cierra al click-outside.
class AppLauncherOverlay : public Overlay {
public:
    AppLauncherOverlay(Grect rect);

    //Sub-routing de click sobre el grid. Si cae en una celda → lanza la app y
    //se auto-oculta. Si cae en el padding del overlay → no-op (el click-outside
    //dismiss lo maneja el dispatchMouse via dismissAllModal).
    void onClickDown(Gpoint local) override;

    //Notifica al MainToolBar para que null-ee su alias `_launcher`. Evita
    //dangling-pointer cuando el overlay se cierra por click-outside vía
    //OverlayManager::dismissAllModal.
    void onDismiss() override;

private:
    AppGridContent *_grid;   //alias del _content casteado — ownership vive en Overlay::_content
};

#endif
