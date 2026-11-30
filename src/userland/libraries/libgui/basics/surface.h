#ifndef SURFACE_H
#define SURFACE_H

//Payload legado — el createWindow moderno ya no usa esta struct en el wire
//(F2 introdujo WindowCreatedPayload en mkfreewire.h que combina puntero +
//shm key + geometria en un unico envio). SurfaceGeometry sigue vivo por su
//campo `seq` — usado en el handshake EVENT_RESIZE_REQUEST ↔ WINDOW_ACK_RESIZE.
//
//La abstraccion de superficie con invalidacion/present vive en isurface.h
//(interfaz ISurface) + client/windowsurface.h (impl concreta).
struct SurfaceGeometry {
    int width;
    int height;
    int stride;
    int seq;         //monotonico por ventana — ACK matching (EVENT_RESIZE_REQUEST ↔ csResizeCommit)
};

#endif
