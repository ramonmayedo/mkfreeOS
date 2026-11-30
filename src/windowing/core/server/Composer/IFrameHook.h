#ifndef IFRAMEHOOK_H
#define IFRAMEHOOK_H

//Callback ejecutado por Composer bajo g_stateMutex, al inicio de
//buildFrame, ANTES del snapshot. Momento único seguro: render
//anterior ya terminó (~RenderFrame corrió) y el próximo aún no
//comenzó.
//
//Usado por WindowService para aplicar csResizeCommit encolados sin
//race con render (Window::commitPending muta frameRect/resizeBitmap;
//ejecutarlo con render en curso corrompía el snapshot y producía
//pixels basura al redimensionar).
//
//Composer no conoce la implementación — solo invoca. La queue y el
//conocimiento de Window* viven en el implementador (WindowService).
class IFrameHook {
public:
    virtual ~IFrameHook() {}
    virtual void onBeforeBuildFrame() = 0;
};

#endif
