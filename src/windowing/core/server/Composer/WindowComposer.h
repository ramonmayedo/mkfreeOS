#ifndef WINDOWCOMPOSER_H
#define WINDOWCOMPOSER_H

#include <basics/grect.h>
#include "RenderFrame.h"   // RenderWindow, RenderSurface, eWindowRenderMode

class DecorationRenderer;
class IDecorationTheme;
class IWindowShape;
class ISynchronization;

//Capa de composicion de ventanas. Owna la DecorationRenderer (y por
//transitividad las shapes del tema) y el mapa de RenderSurface* de deco,
//keyed por wid. El Composer solo despacha por frameType e invoca
//composeWindow sin conocer Window* ni los detalles internos.
class WindowComposer {
public:
    WindowComposer(IDecorationTheme* decoTheme, ISynchronization* sync);
    ~WindowComposer();

    //Ciclo de vida de la surface de deco para una ventana.
    //Todos los metodos se llaman bajo g_stateMutex desde el service layer.
    void           createDecoSurface(int wid, int width, int height);
    RenderSurface* getDecoSurface(int wid);
    void           releaseWindowDecoRef(int wid);   //ventana destruida → suelta su ref
    void           resizeDecoSurface(int wid, int width, int height); //resize confirmado

    //Ancho fijo del RenderSurface de deco. Fijar antes de createDecoSurface
    //(desde WindowServer tras conocer maximizedRect). Todas las deco
    //surfaces se alocan a este width — no se reasignan en resize, evitando
    //el churn de `new RenderSurface` y el swap del _decoTable en runtime.
    void           setMaxDecoWidth(int w) { _maxWidth = w; }

    //Compone UNA ventana (deco + content) sobre dest (back buffer),
    //clipeado al damageRect. destStride = row-width del back buffer.
    //La deco ya fue pintada (si estaba dirty) en buildFrame bajo lock.
    void composeWindow(const RenderWindow& rw, int* dest, int destStride,
                       const Grect& damageRect);

    //Getter para callers externos (WindowService, buildFrame).
    DecorationRenderer* decoration() { return _decoration; }

private:
    DecorationRenderer*   _decoration;    //owned
    ISynchronization*     _sync;          //not owned

    //Lookup O(1) de surface de deco por wid. wid es secuencial desde 1
    //(asignado por WindowManager::_widSeq). MAX_WID cubre sesiones largas.
    static const int      MAX_WID = 512;
    RenderSurface*        _decoTable[MAX_WID];  //owned; null = sin surface

    //Ancho fijo con el que se alocan las deco surfaces. 0 = comportamiento
    //legacy (aloca al ancho pasado a createDecoSurface). Setter setMaxDecoWidth
    //lo activa antes de que se cree la primera ventana.
    int                   _maxWidth = 0;

    //Contexto compartido entre las dos llamadas a composeWindowBitmap
    //(deco y content) de una misma ventana.
    struct ComposeContext {
        IWindowShape*     shape;
        int               left, top;
        int               width, height;
        int               srcStride;
        eWindowRenderMode mode;
        int               opacity;
    };

    void composeWindowBitmap(int* src, int* dest, int destStride,
                             const Grect& drawRect, const ComposeContext& ctx);
    void composeOpaque(int* src, int* dest, int destStride,
                       const Grect& drawRect, const ComposeContext& ctx);
    void composeAlpha (int* src, int* dest, int destStride,
                       const Grect& drawRect, const ComposeContext& ctx);
    //Blend delega en BitmapBlitter::blendRow (compartido con OverlayComposer).
};

#endif
