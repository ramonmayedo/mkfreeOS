# Window manager — z-order, focus, events, overlays

**Files:** `src/windowing/core/server/WindowManager/`, `src/windowing/core/server/OverlayManager/`, `src/windowing/core/server/Services/`

---

## WindowManager

`WindowManager` is the authority on which windows exist, in what order they appear, and which one has focus. It also owns the top-level frame singletons (Desktop, MainToolBar).

```cpp
class WindowManager : public IWindowStack {
    // IWindowStack — consumed by Composer::buildFrame
    int    count()             const override;
    Frame* getFrame(int index) override;

    // Frame lifecycle
    void    addFrame(Frame* frame);     // singleton frames (Desktop, MainToolBar)
    int     createWindow(Window* w);    // inserts into z-order, assigns wid
    void    show(int wid);
    void    hide(int wid);
    void    minimize(int wid);
    void    maximize(int wid);
    void    close(int wid);
    Window* findById(int wid);

    // Semantic actions (policy entry points)
    void requestClose(Window* w);
    void requestMinimize(Window* w);
    void requestMaximize(Window* w);
    void requestRestore(Window* w);

    // Focus
    Frame* activeWindow() const;
    void   activate(Frame* f);

    // Hit-testing (no state mutation)
    Frame* hitTest(Gpoint& point);
    Frame* hitTestOnly(Gpoint& point);  // skip non-window frames

    // Menus
    void   apendMenu(Menu* menu);
    void   closeMenu();

    // Overlay insertion (called by OverlayManager)
    void   addOverlay(Frame* f);
    void   removeOverlay(Frame* f);

private:
    Clist<Frame*>* _zOrder;       // visible stack; end = topmost
    Clist<Frame*>* _minWindows;   // hidden (minimized)
    Window*        _registry[512];// O(1) wid → Window*
    Frame*         _active;       // focused window
    int            _widSeq;       // next wid (1-based)
};
```

---

## Z-order

The z-order list runs bottom-to-top: index 0 is the Desktop (furthest back), the last entry is the MainToolBar (always on top). New windows insert just before the toolbar:

```cpp
int WindowManager::createWindow(Window* window) {
    window->setWindowsId(_widSeq++);
    _zOrder->insert(_zOrder->count() - 1, window);  // before toolbar
    _registry[window->id()] = window;
    emit(WindowCreated, window->id());
    return 0;
}

void WindowManager::bringToFront(Frame* frame) {
    _zOrder->remove(frame);
    _zOrder->insert(_zOrder->count() - 1, frame);  // still before toolbar
}
```

`Composer::buildFrame` iterates `IWindowStack` bottom-to-top, so the last entry is painted on top. `hitTest` iterates in reverse (topmost-first).

---

## Hit-testing

```cpp
Frame* WindowManager::hitTest(Gpoint& point) {
    // Reverse iteration: topmost first
    for (int i = _zOrder->count() - 1; i >= 0; i--) {
        Frame* f = _zOrder->getItem(i);
        if (f->drawRect.contains(point)) return f;
    }
    return _nullWindow;   // sentinel, never null
}
```

`hitTestOnly` additionally skips non-window frames (desktop, toolbar), used during resize edge detection.

---

## Focus and activation

```cpp
void WindowManager::activate(Frame* frame) {
    if (frame == 0 || frame == _nullWindow) return;
    if (frame->isWindow()) {
        bringToFront(frame);
        emit(WindowActivated, frame->id());
    }
    _active = frame;
    if (_damageSink) _damageSink->invalidateWindow(frame);
}
```

Activation: brings the frame to the front of the z-order (below toolbar), marks it dirty for the compositor, fires a `WindowActivated` event on the `WindowEventBus`.

---

## Event dispatch path

Events flow from hardware threads → `EventQueue` → `EventDispatcher` → `WindowServer::dispatch`.

```
clientReaderThread          mouseThread / keyboardThread
  recv(socket)                read(mouseFd) / read(keyboardFd)
  → push CommandEvent         → push MouseEvent / KeyEvent
         │                            │
         └────────────────────────────┘
                   EventQueue (semaphore-guarded FIFO)
                            │
                   EventDispatcher (single thread)
                     lock(g_stateMutex)
                     WindowServer::dispatch(ev)
                     unlock()
```

### WindowServer::dispatch

```cpp
void WindowServer::dispatch(IEvent* ev) {
    switch (ev->type()) {
    case evMouseMove:
        dispatchMouse((MouseEvent*) ev);
        break;
    case evCommand:
        executeCommand(ce->fd, ce->mtype, ce->p1, ce->p2,
                       ce->payload, ce->payloadLen);
        break;
    case evKeyDown:
    case evKeyUp:
        deliver(windowManager->activeWindow(), ev);  // focused window
        break;
    case evTimer: {
        TimerEvent* te = (TimerEvent*) ev;
        deliver(windowManager->findById(te->targetWindow), ev);
        break;
    }
    }
}
```

Keyboard and timer events always go to the active (focused) window. Mouse events are routed separately.

---

## Mouse event routing

```cpp
void WindowServer::dispatchMouse(MouseEvent* me) {
    // 1. Update cursor position
    if (me->dx || me->dy) ctx->moveCursor(me->dx, me->dy);
    Gpoint pos = ctx->cursorPosition();

    // 2. Click DOWN
    if (me->button != 0 && !_mouseClicked) {
        // Overlays intercept first
        Overlay* ov = overlayManager->hitTest(pos);
        if (ov) {
            ov->onClickDown({ pos.x() - ov->drawRect.x(),
                              pos.y() - ov->drawRect.y() });
            _mouseClicked = true;
            return;
        }

        // Click outside overlays → dismiss modal overlays
        overlayManager->dismissAllModal();

        // Activate window under cursor
        Frame* hit = windowManager->hitTest(pos);
        windowManager->activate(hit);

        // Deliver to frame type
        if (hit->frameType == ftWindow) {
            Window* w = (Window*) hit;
            int x = pos.x() - w->drawRect.x() - 1;
            int y = pos.y() - w->drawRect.y() - 24;
            w->onClickDown(me->button, pos);   // decoration hit-test (see below)
            postEventToClient(w->clientFd, EVENT_CLICK_DOWN, x, y);
        } else if (hit->frameType == ftToolBar) {
            mainToolBar->onClickDown(pos);
        } else if (hit->frameType == ftMenu) {
            ((Menu*) hit)->onClickDown(pos);
        }
        _mouseClicked = true;
    }

    // 3. Click UP
    if (_mouseClicked && me->button == 0) {
        Frame* active = windowManager->activeWindow();
        if (active->frameType == ftWindow) {
            Window* w = (Window*) active;
            w->onClickUp(pos);
            postEventToClient(w->clientFd, EVENT_CLICK_UP,
                              pos.x() - w->drawRect.x() - 1,
                              pos.y() - w->drawRect.y() - 24);
        }
        _mouseClicked = false;
    }

    // 4. Move
    if (me->dx || me->dy) {
        Frame* active = windowManager->activeWindow();
        if (active->frameType == ftWindow) {
            Window* w = (Window*) active;
            if (w->onMoveActive) {
                w->changePosition(pos);   // drag; accumulate _candidateRect
            } else if (w->drawRect.contains(pos)) {
                postEventToClient(w->clientFd, EVENT_MOUSE_MOVE,
                                  pos.x() - w->drawRect.x() - 1,
                                  pos.y() - w->drawRect.y() - 24);
            }
        }
        // Toolbar hover is independent of active window
        if (mainToolBar->drawRect.contains(pos)) mainToolBar->onHoverMove(pos);
        else                                     mainToolBar->onHoverLeave();
    }

    // 5. Wheel
    if (me->dz) {
        Frame* active = windowManager->activeWindow();
        if (active->frameType == ftWindow)
            postEventToClient(((Window*) active)->clientFd,
                              EVENT_MOUSE_WHEEL, me->dz, 0);
    }
}
```

---

## Decoration hit-testing (title bar buttons)

When a click arrives on a `ftWindow`, `Window::onClickDown` delegates to `DecorationRenderer::hitTest` before forwarding to the client:

```cpp
void Window::onClickDown(eMauseButton button, Gpoint point) {
    Gpoint local(point.x() - drawRect.x(), point.y() - drawRect.y());
    DecoHitAction hit = decoration()->hitTest(this, local);

    if (button == mbLeft) {
        switch (hit) {
        case DH_CLOSE:    windowManager->requestClose(this);    return;
        case DH_MINIMIZE: windowManager->requestMinimize(this); return;
        case DH_MAXIMIZE:
            if (windowState == wtNormal) windowManager->requestMaximize(this);
            else                         windowManager->requestRestore(this);
            return;
        case DH_TITLE_DRAG:
            onMoveActive = true;
            movePosition = point;
            _candidateRect = drawRect;
            return;
        default: break;
        }
    }
    // Click in content area → forwarded to client by dispatchMouse
}
```

If the click lands in the title bar drag zone, the window enters drag mode. Each subsequent `MouseMove` event calls `Window::changePosition`, which updates `_candidateRect`. The compositor flushes the accumulated drag rect once per frame via `requestDragDamage`.

---

## OverlayManager

Transient on-screen elements (hover previews, context menus, the app launcher) are `Overlay` objects managed by `OverlayManager`. They live in the z-order like any other frame, but `OverlayManager` owns their lifecycle.

```cpp
class OverlayManager {
    Overlay* show(Overlay* o, Grect rect);    // insert into z-order, track in _active
    void     hide(Overlay* o);               // remove, call onDismiss(), delete
    void     reposition(Overlay* o, Grect r);
    Overlay* hitTest(Gpoint pos);            // topmost-first
    void     dismissAllModal();              // close all modal overlays
};
```

`dismissAllModal` is called on every click that does not land on an overlay. This is the "click outside to close" mechanism for context menus and popup panels.

### Overlay base class

```cpp
class Overlay : public Frame {
    int     opacity() const;             // default 220 (semi-transparent)
    bool    isModal() const;             // triggers dismissAllModal on outside click
    void    refresh();                   // decorator(bg) → content repaint
    virtual void onClickDown(Gpoint local) {}
    virtual void onDismiss() {}          // called by hide(), before delete
};
```

Each overlay composes a background chrome and content through two strategy objects:

```cpp
class OverlayDecorator {
    virtual void paint(GcanvasPainter* p, Grect outer, Grect& contentOut) = 0;
};

class OverlayContent {
    virtual void paint(GcanvasPainter* p, Grect contentRect) = 0;
};
```

`DefaultOverlayDecorator` fills a rounded dark background with a 1 px border and deflates the rect for the content area.

---

## Desktop and MainToolBar

Both are `Frame` subclasses added to the z-order at server startup (`WindowServer::onActivate`). They are not `Window` objects — they have no client connection and are managed entirely by the server.

**Desktop** (`ftDesktop`) — lowest z-order entry, renders the wallpaper bitmap.

**MainToolBar** (`ftToolBar`) — highest z-order entry (last in list), always visible. It subscribes to `WindowEventBus` and tracks:

| Event | Action |
|---|---|
| `WindowCreated` | Adds an app icon slot |
| `WindowActivated` | Highlights the active slot |
| `WindowMinimized` | Dims the slot |
| `WindowClosed` | Removes the slot |

On hover, a dwell timer triggers `WindowPreviewOverlay` (a live thumbnail of the window surface). Clicking the grid icon in the corner opens `AppLauncherOverlay`.

---

## Frame type summary

| `eFrameType` | Class | Managed by | Notes |
|---|---|---|---|
| `ftDesktop` | `Desktop` | WindowServer (singleton) | Wallpaper; always at bottom |
| `ftWindow` | `Window` | WindowService / client | Decorated client window |
| `ftMenu` | `Menu` | WindowManager | Right-click context menu |
| `ftToolBar` | `MainToolBar` | WindowServer (singleton) | System taskbar; always on top |
| `ftOverlay` | `Overlay` subclass | OverlayManager | Transient popups, previews |

---

## WindowEventBus

`MainToolBar` and other server-side observers subscribe to `WindowEventBus` via `IWindowEventListener`:

```cpp
class IWindowEventListener {
    virtual void onWindowEvent(WindowEvent& ev) = 0;
};

// WindowEvent kinds
enum WindowEvent { WindowCreated, WindowActivated, WindowMinimized,
                   WindowMaximized, WindowRestored, WindowClosed };
```

`WindowManager::emit` publishes events synchronously (under `g_stateMutex`). Listeners must not block.
