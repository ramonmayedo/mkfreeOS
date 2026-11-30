#ifndef RENDERFRAME_H
#define RENDERFRAME_H
#include <basics/grect.h>
#include <basics/damageregion.h>
#include "../Services/Frame.h"           // eFrameType
#include "../Services/windows/Window.h"  // eWindowRenderMode
#include "cursorComposer.h"              // CursorState
#include "RenderSurface.h"

class IWindowShape;

//Snapshot inmutable de una ventana visible para UN frame.
//  contentPixels: puntero a SHM del cliente — valido indefinidamente (sin shmdt).
//  decoration:    RenderSurface* ya acquire()'d en buildFrame; el dtor libera.
//No copiable — ownership unica de decoration.
struct RenderWindow {
    eFrameType        type;
    Grect             drawRect;
    const int*        contentPixels;   //SHM raw — sin ownership
    int               contentStride;   //row-width del buffer de contenido
    RenderSurface*    decoration;      //null si !ftWindow; ya acquire()'d
    eWindowRenderMode renderMode;
    int               opacity;
    IWindowShape*     shape;           //owned por DecorationRenderer — seguro como ptr

    RenderWindow() : type(ftNone), contentPixels(0), contentStride(0),
                     decoration(0), renderMode(wrOpaque), opacity(255), shape(0) {}
    ~RenderWindow() { if (decoration) decoration->release(); }

    RenderWindow(const RenderWindow&)            = delete;
    RenderWindow& operator=(const RenderWindow&) = delete;
};

//Snapshot completo del estado visual para un frame.
//buildFrame() lo rellena bajo g_stateMutex; render() lo consume fuera del lock.
struct RenderFrame {
    static const int MAX_WINDOWS = 64;
    RenderWindow  windows[MAX_WINDOWS];
    int           windowCount;
    CursorState   cursor;
    DamageRegion  damage;

    RenderFrame() : windowCount(0) {}
};

#endif
