#include "Window.h"
#include "../WindowServer.h"
#include "../../WindowManager/WindowManager.h"
#include "../../Composer/Composer.h"
#include "../../Composer/DecorationRenderer.h"
#include "../../Composer/Cursor.h"
#include "../interface/ICursorManager.h"
#include <basics/font.h>
#include <stdio.h>

extern WindowServer * windowServer;

//Callbacks del context menu del titulo. Delegan al WM (unico punto de
//decision para acciones de estado de ventana).
void onClickItemClose(Frame *sender) {
    windowServer->windowManager->requestClose((Window*) sender);
}

void onClickItemMaximized(Frame *sender) {
    windowServer->windowManager->requestMaximize((Window*) sender);
}

void onClickRestore(Frame *sender) {
    windowServer->windowManager->requestRestore((Window*) sender);
}

void onClickMinimized(Frame *sender) {
    windowServer->windowManager->requestMinimize((Window*) sender);
}

Window::Window(Grect rect, ISharedMemory* shm) : Frame(rect, shm) {
    width = rect.width();
    height = rect.height();
    clientFd = -1;
    caption = "New Windows";
    iconPath = "";
    onMoveActive = false;
    drawTitleBar = true;
    beforeSize = rect;
    windowStyle = wsNormal;
    windowState = wtNormal;
    resizeDirection = wpNone;
    _candidateRect = rect;
    //ACK protocol state. Sin pending inicialmente.
    _pendingRect = rect;
    _latestPendingRect = rect;
    _pendingSeq = 0;
    _lastCommittedSeq = 0;
    _hasPending = false;
    _opacity = 255;   //ventana opaca por default
    _renderMode = wrOpaque;   //cache del switch — sync con _opacity
    _decoDirty = true;        //primer compose pinta la deco
    _shape = 0;       //el server las inyecta con setShapes tras el ctor
    _rectShape = 0;
    frameType = ftWindow;
    //Context menu (right-click en titulo). Carga local del Marlett — se libera
    //al final del ctor. Los bitmaps de los items retienen el raster generado.
    Gfont* menuFont = new Gfont("a/system/fonts/Marlett.fnt");
    const int menuBg = 0x00e3e3e3;
    const int menuFg = 0x00000000;
    menuTitle = new Menu(Grect(0, 0, 100, 250), this);
    MenuItem* mi;
    mi = new MenuItem("Restaurar", 0);
    mi->onClickItem = onClickRestore;
    mi->bitmap = new GgraphicsBitmap(menuFont, menuBg, menuFg, '2');
    menuTitle->addItem(mi);
    mi = new MenuItem("Minimizar", 2);
    mi->onClickItem = onClickMinimized;
    mi->bitmap = new GgraphicsBitmap(menuFont, menuBg, menuFg, '0');
    menuTitle->addItem(mi);
    mi = new MenuItem("Maximizar", 3);
    mi->onClickItem = onClickItemMaximized;
    mi->bitmap = new GgraphicsBitmap(menuFont, menuBg, menuFg, '1');
    menuTitle->addItem(mi);
    mi = new MenuItem("Close", 4);
    mi->onClickItem = onClickItemClose;
    mi->bitmap = new GgraphicsBitmap(menuFont, menuBg, menuFg, 'r');
    menuTitle->addItem(mi);
    menuTitle->repaint();
    delete menuFont;
    //La surface de deco se crea en WindowService::createWindow tras asignar wid,
    //y se owna por WindowComposer (RenderSurface refcounted).
}

Window::~Window() {
    delete(painter);
    delete(menuTitle);
}

void Window::setShapes(IWindowShape* normal, IWindowShape* rect) {
    _shape     = normal;
    _rectShape = rect;
}

IWindowShape* Window::activeShape() const {
    return (windowState == wtMaximized) ? _rectShape : _shape;
}

void Window::setWindowsId(int id) {
    wid = id;
}

void Window::onMouseMove(Gpoint point) {
    eResizeDirection aresizeDirection[3][3] = {
        {wpTopLeft, wpTop, wpTopRight},
        {wpLeft, wpNone, wpRight},
        {wpBottomLeft, wpBottom, wpBottomRight},
    };
    eCursorType cursorType[3][3] = {
        {ctResizeDiagonalLeft, ctResizeVertical, ctResizeDiagonalRight},
        {ctResizeHorizontal, ctArrow, ctResizeHorizontal},
        {ctResizeDiagonalRight, ctResizeVertical, ctResizeDiagonalLeft},
    };
    if (drawTitleBar == false) return;
    Gpoint title = point;
    title.move(-drawRect.x(), -drawRect.y());
    int x = 1, y = 1;
    if (title.x() < 5) x = 0;
    else if (title.x() > width - 5) x = 2;
    if (title.y() < 5) y = 0;
    else if (title.y() > height - 5) y = 2;
    resizeDirection = aresizeDirection[y][x];
    //Cursor vive fuera del composer ahora — delegamos via getter.
    windowServer->composer->cursor()->setCursor(cursorType[y][x]);
}

void Window::onClickDown(eMauseButton mauseButton, Gpoint point) {
    Gpoint local = point;
    local.move(-drawRect.x(), -drawRect.y());
    DecoHitAction hit = windowServer->composer->decoration()->hitTest(this, local);
    if (mauseButton == mbLeft) {
        //Botones de deco: el dispatcher (onClickDown) traduce hit → requestX.
        //El WM nunca sabe que existen botones; solo recibe la accion semantica.
        if (hit == DH_CLOSE) {
            windowServer->windowManager->requestClose(this);
            return;
        }
        if (hit == DH_MINIMIZE) {
            windowServer->windowManager->requestMinimize(this);
            return;
        }
        if (hit == DH_MAXIMIZE) {
            if (windowState == wtNormal) windowServer->windowManager->requestMaximize(this);
            else                         windowServer->windowManager->requestRestore(this);
            return;
        }
        if (hit == DH_TITLE_DRAG) {
            onMoveActive = true;
            movePosition = point;
            _candidateRect = drawRect;
            return;
        }
        //Fuera de deco: resize corner activo (drag interactivo).
        if (resizeDirection != wpNone) {
            onMoveActive = true;
            movePosition = point;
            _candidateRect = drawRect;
        }
    } else if (mauseButton == mbRight && resizeDirection == wpNone) {
        if (hit == DH_TITLE_DRAG) windowServer->apendMenu(menuTitle);
    }
}

void Window::onClickUp(Gpoint point) {
    if (onMoveActive) {
        //Commit final del ultimo rect encolado — sin esperar el proximo tick.
        //Garantiza que al soltar el mouse la ventana quede EXACTAMENTE en el
        //rect final (no perdemos los ultimos pixeles del drag).
        windowServer->composer->commitResize(this);
    }
    onMoveActive = false;
}

void Window::resizeWindow(Grect rect) {
    if (width == rect.width() && height == rect.height()) {
        //Solo cambio de posicion (o repint de deco): aplicar directo, no
        //hay reflow de painter que requiera ACK del cliente.
        Grect oldDrawRect = drawRect;
        drawRect = rect;
        //El estado del boton max/restore puede haber cambiado; el compositor
        //re-pinta en el proximo compose (dirty flag).
        markDecoDirty();
        windowServer->composer->invalidateRegion(oldDrawRect);
        windowServer->composer->invalidateWindow(this);
        return;
    }
    //Cambio de dims: ACK protocol. Actualizar siempre la geometria candidata.
    //Si ya hay un EVENT_RESIZE_REQUEST en vuelo, no enviar otro — el siguiente
    //se despacha desde commitPending cuando llegue el ACK. Esto evita inundar
    //al cliente con N eventos por frame durante drag interactivo a 60Hz.
    _latestPendingRect = rect;
    if (_hasPending) return;
    _pendingRect = rect;
    _pendingSeq++;
    _hasPending  = true;
    //Postea EVENT_RESIZE_REQUEST + geom al EventObject del owner. El thread caller
    //(reader/render/dispatcher) drena y flushea fuera del lock.
    windowServer->resizeWindow(this);
}

void Window::setOpacity(int val) {
    if (val < 0) val = 0;
    if (val > 255) val = 255;
    if (val == _opacity) return;
    _opacity = val;
    //Sync del cache — asi el compositor solo consulta renderMode() en el
    //hot path, sin la comparacion int cada frame.
    _renderMode = (_opacity >= 255) ? wrOpaque : wrAlpha;
    //Damage: la ventana se re-blit con nuevo alpha; fondo detras debe redraw
    //porque el blending necesita el pixel dest actualizado.
    windowServer->composer->invalidateRegion(drawRect);
}

void Window::commitPending(int seq) {
    if (!_hasPending || seq != _pendingSeq) return;   //ACK obsoleto o sin pending
    Grect oldDrawRect = drawRect;
    width  = _pendingRect.width();
    height = _pendingRect.height();
    frameRect.setwidth(width);
    frameRect.setheight(height);
    drawRect = _pendingRect;
    painter->canvas->resizeBitmap(width, height);
    windowServer->composer->resizeDecoSurface(wid, width,
        windowServer->composer->decoration()->titleHeight());
    //Bitmap reallocado con las nuevas dims — sin contenido pintado. El
    //flag garantiza que el proximo compose lo pinte antes de blitear.
    markDecoDirty();
    windowServer->composer->invalidateRegion(oldDrawRect);
    windowServer->composer->invalidateWindow(this);
    windowServer->sendSwapReady(this);
    _lastCommittedSeq = seq;
    _hasPending = false;
    //Si el drag continuo durante el round-trip del ACK, hay una geometria
    //candidata mas reciente: despachar el siguiente EVENT_RESIZE_REQUEST ahora.
    if (_latestPendingRect.width() != width || _latestPendingRect.height() != height) {
        _pendingRect = _latestPendingRect;
        _pendingSeq++;
        _hasPending  = true;
        windowServer->resizeWindow(this);
    }
}

void Window::maximized() {
    beforeSize = drawRect;
    windowState = wtMaximized;
    resizeWindow(windowServer->maximizedRect);
}

void Window::restore() {
    Grect ham[4];
    windowState = wtNormal;
    resizeWindow(beforeSize);
    int countRect = beforeSize.subtract(windowServer->maximizedRect, ham);
    for (int i = 0; i < countRect; i++)
        windowServer->composer->drawRectIntersect(ham[i]);
}

void Window::minimized() {
    windowState = wtMinimized;
    windowServer->windowManager->minimize(this->id());
}

void Window::close() {
    //Sacar del z-order ANTES de notificar: el compositor deja de renderizar la
    //ventana y el hit-test deja de bloquear el mouse. closeFrame() NO toca la SHM.
    windowServer->windowManager->close(this->id());
    //Notificar al cliente para que llame exit(). El cleanup real de SHM lo hace
    //WindowService::destroyWindow() cuando el server detecta la desconexion del socket.
    windowServer->notifyWindowClosed(this);
    //delete(this);  //movido a WindowService::destroyWindow() via HandleTable close
}

void Window::setIcon(const char* path) {
    iconPath = path ? path : "";
    //Nuevo icono → deco dirty. Compositor pinta en el proximo tick.
    markDecoDirty();
    windowServer->composer->invalidateWindow(this);
}

void Window::setCaption(const char* c) {
    caption = c ? c : "";
    markDecoDirty();
    windowServer->composer->invalidateWindow(this);
}

bool Window::changePosition(Gpoint point) {
    translation = point - movePosition;
    movePosition = point;
    int dx = translation.x();
    int dy = translation.y();
    if (dx == 0 && dy == 0) return false;
    if (windowState == wtMaximized) {
        windowState = wtNormal;
        //Repint del boton max/restore por el cambio de estado.
        markDecoDirty();   //buildFrame repinta bajo lock en el proximo frame
    }

    int newWidth = 0, newHeight = 0;
    switch (resizeDirection) {
        case wpNone:
        {
            Grect oldDrawRect = drawRect;
            drawRect.move(translation);
            //Coalesce: solo el PRIMER oldRect del drag persiste; los intermedios
            //se descartan. Composer flushea (originalOld + drawRect actual) al
            //inicio de buildFrame.
            windowServer->composer->requestDragDamage(this, oldDrawRect);
            return true;
        };
        //Ramas de resize: mutamos _candidateRect (NO drawRect). El
        //ResizeManager aplicara resizeWindow(_candidateRect) en el proximo
        //tick del renderThread (60Hz). Los drawRectIntersect que antes
        //repintaban la zona reducida son redundantes: resizeWindow ya
        //invalida oldDrawRect + newDrawRect en el tick.
        case wpTop:
        {
            newHeight = -dy;
            _candidateRect.move(0, dy);
            break;
        }
        case wpBottom:
        {
            newHeight = dy;
            break;
        }
        case wpLeft:
        {
            newWidth = -dx;
            _candidateRect.move(dx, 0);
            break;
        }
        case wpRight:
        {
            newWidth = dx;
            break;
        }
        case wpTopLeft:
        {
            newHeight = -dy;
            newWidth = -dx;
            _candidateRect.move(dx, dy);
            break;
        }
        case wpTopRight:
        {
            newHeight = -dy;
            newWidth = dx;
            _candidateRect.move(0, dy);
            break;
        }
        case wpBottomLeft:
        {
            newHeight = dy;
            newWidth = -dx;
            _candidateRect.move(dx, 0);
            break;
        }
        case wpBottomRight:
        {
            newHeight = dy;
            newWidth = dx;
            break;
        }
        default: return false;
    };
    //Base = _candidateRect (no width/height, que solo se actualizan al aplicar
    //resizeWindow). Asi acumulamos deltas correctamente entre MouseMoves.
    int mWidth  = newWidth  + _candidateRect.width();
    int mHeight = newHeight + _candidateRect.height();
    int maximizedHeight = windowServer->maximizedRect.height();
    int maximizedWidth  = windowServer->maximizedRect.width();
    mWidth  = (mWidth  < 100 ? 100 : (mWidth  > maximizedWidth  ? maximizedWidth  : mWidth));
    mHeight = (mHeight < 30  ? 30  : (mHeight > maximizedHeight ? maximizedHeight : mHeight));
    _candidateRect.setwidth(mWidth);
    _candidateRect.setheight(mHeight);
    //Encolar en el composer. Si ya habia pending, sobrescribe (coalesce).
    //Se aplica en el proximo present() antes de la fase de damage/compose.
    windowServer->composer->requestResize(this, _candidateRect);
    return true;
}