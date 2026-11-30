
#ifndef WINDOW_H
#define WINDOW_H
#include <basics/cstring.h>
#include "../Frame.h"
#include "../desktop/Menu.h"
#include "../interface/IServerWindowDecoration.h"
#include "../../Composer/DecorationRenderer.h"
class IWindowShape;
#define  maxSpaceResize  3

enum eWindowStyle {
    wsNormal, wsBack, wsTop
};

enum eWindowState {
    wtNormal, wtMinimized, wtMaximized
};

enum eMauseButton {
    mbLeft = 1, mbRight = 2, mbMiddle = 4
};

enum eResizeDirection {
    wpNone, wpLeft, wpRight, wpTop, wpBottom,
    wpTopLeft, wpTopRight, wpBottomLeft, wpBottomRight
};

//Modo de render de la ventana. Derivado de `_opacity` en `setOpacity`
//para que el hot path del compositor NO tenga que consultar el int
//opacity cada frame.
enum eWindowRenderMode {
    wrOpaque,   //fastCopy path — sin blending, opacity irrelevante
    wrAlpha     //blend "over" — respeta w->opacity()
};

class Window : public Frame, public IServerWindowDecoration {
public:
    //Altura de la barra de titulo: fuente unica en el tema, se lee via
    //`windowServer->composer->decoration()->titleHeight()`.

    Gpoint translation;
    eWindowStyle windowStyle;
    eWindowState windowState;
    bool onMoveActive;
    Menu *menuTitle;
    int width, height;
    int wid;
    int clientFd;    //fd del socket AF_LOCAL con el cliente
    //painter (heredado de Frame) contiene el CONTENIDO del cliente (shared).
    //La surface de deco (title bar + botones) la owna WindowComposer via
    //RenderSurface refcounted — Window no tiene painter de deco.
    Window(Grect rect, ISharedMemory* shm);
    void setWindowsId(int id);
    void onClickDown(eMauseButton mauseButton, Gpoint point);
    void onMouseMove(Gpoint point);
    void onClickUp(Gpoint point);
    void resizeWindow(Grect rect);
    //Confirma un pending resize desde el cliente (matched por seq).
    void commitPending(int seq);
    //Opacity global (0-255). 255 = opaca (default, path rapido con copyBuffers).
    //<255 = compositor aplica blending pixel-by-pixel.
    void setOpacity(int val);
    int  opacity() const { return _opacity; }
    //Cache del switch OPAQUE/ALPHA — sync'ed en `setOpacity` para que el
    //composer no consulte opacity cada frame.
    eWindowRenderMode renderMode() const { return _renderMode; }
    //Cache del bitmap del deco. Los setters (setCaption/setIcon/etc.)
    //marcan dirty; el compositor pinta al principio del compose de esta
    //ventana. Coalesce multiples cambios en el mismo tick a un solo paint.
    //TODO: llamar `markDecoDirty` desde `WindowManager::activate` cuando
    //el tema empiece a distinguir foco activo/inactivo.
    void markDecoDirty()      { _decoDirty = true;  }
    void clearDecoDirty()     { _decoDirty = false; }
    bool decoDirty() const    { return _decoDirty;  }
    bool changePosition(Gpoint point);
    void setIcon(const char* path);
    void setCaption(const char* c);
    void maximized();
    void restore();
    void minimized();
    void close();
    bool isWindow() const override { return true; }
    int  id()      const override  { return wid; }

    //Inyeccion de shapes: el server las setea justo despues del ctor.
    //`normal` es la rounded, `rect` es la de fallback para maximizadas.
    //Owned por DecorationRenderer — Window solo referencia.
    void          setShapes(IWindowShape* normal, IWindowShape* rect);
    //Devuelve la shape activa segun el estado. Composer la consulta
    //per-pixel para decidir si escribe o skipea.
    IWindowShape* activeShape() const;
    ~Window();

    //IServerWindowDecoration — leido por DecorationRenderer. string::c_str() no
    //es const en cstring.h; const_cast para respetar override const.
    int         frameWidth()  const override { return width; }
    const char* title()       const override { return const_cast<string&>(caption).c_str(); }
    const char* icon()        const override { return const_cast<string&>(iconPath).c_str(); }
    bool        isMaximized() const override { return windowState == wtMaximized; }
    bool        hasTitleBar() const override { return drawTitleBar; }

    string caption;
    string iconPath;
private:
    Grect beforeSize;
    Gpoint movePosition;
    eResizeDirection resizeDirection;
    bool drawTitleBar;
    //Rect target del drag interactivo. Acumula deltas dx/dy entre ticks del
    //ResizeManager (60Hz). Se semilla en onClickDown; changePosition lo
    //actualiza en cada MouseMove; el ResizeManager aplica resizeWindow(_candidateRect)
    //una vez por frame. drawRect/painter NO se tocan hasta el tick.
    Grect _candidateRect;
    //Shapes inyectadas por el server (owned por DecorationRenderer).
    IWindowShape* _shape;       //normal (rounded)
    IWindowShape* _rectShape;   //fallback rectangular (maximizada)

public:
    //Pending resize state (ACK protocol). resizeWindow guarda aqui y envia
    //EVENT_RESIZE_REQUEST al cliente. commitPending aplica cuando llega csResizeCommit.
    //Compositor sigue usando drawRect/width/height (active) hasta el commit.
    //_latestPendingRect: ultima geometria candidata (actualizada en cada frame de drag).
    //Puede adelantarse a _pendingRect si llegaron mas MouseMoves durante el ACK round-trip.
    Grect _pendingRect;
    Grect _latestPendingRect;
    int   _pendingSeq;
    int   _lastCommittedSeq;
    bool  _hasPending;
    int   _opacity;   //0-255. 255 = opaca. Composer aplica blend si <255.
    eWindowRenderMode _renderMode;   //derivado de _opacity; sync en setOpacity
    bool  _decoDirty; //true = RenderSurface de deco necesita repaint en buildFrame
};

#endif
