# Window resize — edge detection and ACK protocol

**Files:** `src/windowing/core/server/Services/windows/Window.h/.cpp`, `src/windowing/core/server/Composer/Composer.h/.cpp`

---

## Overview

Resizing a window involves two separate concerns:

1. **Edge drag** — the user drags a border or corner; deltas accumulate frame-by-frame until mouse release.
2. **SHM resize handshake** — when the final size is known, the server and client exchange a sequence-numbered pair of messages so the client can reallocate its shared-memory canvas before the compositor switches to the new surface.

---

## Resize edge detection

Every `MouseMove` event that arrives while a window is active triggers edge detection. The window's local mouse position is classified into a 3×3 zone grid (5 px border each side):

```cpp
enum eResizeDirection {
    wpNone,
    wpLeft, wpRight, wpTop, wpBottom,
    wpTopLeft, wpTopRight, wpBottomLeft, wpBottomRight
};
```

```cpp
void Window::onMouseMove(Gpoint point) {
    if (!drawTitleBar) return;

    Grect local = point - drawRect.offset();

    // Classify into 3×3 grid
    int x = 1, y = 1;                     // center = no resize
    if (local.x() < 5)             x = 0; // left border
    else if (local.x() > width-5)  x = 2; // right border
    if (local.y() < 5)             y = 0; // top border
    else if (local.y() > height-5) y = 2; // bottom border

    eResizeDirection dirs[3][3] = {
        { wpTopLeft,    wpTop,    wpTopRight    },
        { wpLeft,       wpNone,   wpRight       },
        { wpBottomLeft, wpBottom, wpBottomRight },
    };
    eCursorType cursors[3][3] = {
        { ctResizeDiagonalLeft,  ctResizeVertical,   ctResizeDiagonalRight },
        { ctResizeHorizontal,    ctArrow,            ctResizeHorizontal    },
        { ctResizeDiagonalRight, ctResizeVertical,   ctResizeDiagonalLeft  },
    };

    resizeDirection = dirs[y][x];
    windowServer->composer->cursor()->setCursor(cursors[y][x]);
}
```

Edge zone layout:

```
 ┌───────────────────────────────────────┐
 │ TL  │        Top        │  TR  │  5px
 ├─────┼───────────────────┼──────┤
 │     │                   │      │
 │  L  │    (content)      │   R  │
 │     │                   │      │
 ├─────┼───────────────────┼──────┤
 │ BL  │       Bottom      │  BR  │  5px
 └───────────────────────────────────────┘
   5px                        5px
```

---

## Drag accumulation

When a click lands in a resize zone (`resizeDirection != wpNone`), the window enters drag mode — the same `onMoveActive` flag used for title-bar drags:

```cpp
void Window::onClickDown(eMauseButton button, Gpoint point) {
    if (button == mbLeft) {
        // ... decoration button checks first ...

        if (resizeDirection != wpNone) {
            onMoveActive   = true;
            movePosition   = point;
            _candidateRect = drawRect;  // snapshot starting geometry
        }
    }
}
```

Each subsequent `MouseMove` event calls `Window::changePosition`, which applies the delta to `_candidateRect` without touching `drawRect` or `width`/`height` yet:

```cpp
bool Window::changePosition(Gpoint point) {
    Gpoint delta = point - movePosition;
    movePosition = point;
    int dx = delta.x(), dy = delta.y();
    if (dx == 0 && dy == 0) return false;

    // Restore from maximized on first drag
    if (windowState == wtMaximized) {
        windowState = wtNormal;
        markDecoDirty();
    }

    // Title-bar drag → move only, no resize
    if (resizeDirection == wpNone) {
        Grect old = drawRect;
        drawRect.move(delta);
        windowServer->composer->requestDragDamage(this, old);
        return true;
    }

    // Resize: adjust _candidateRect origin and dimensions
    int newW = 0, newH = 0;
    switch (resizeDirection) {
    case wpTop:         newH = -dy; _candidateRect.move(0, dy);      break;
    case wpBottom:      newH =  dy;                                   break;
    case wpLeft:        newW = -dx; _candidateRect.move(dx, 0);      break;
    case wpRight:       newW =  dx;                                   break;
    case wpTopLeft:     newH = -dy; newW = -dx; _candidateRect.move(dx, dy); break;
    case wpTopRight:    newH = -dy; newW =  dx; _candidateRect.move(0, dy);  break;
    case wpBottomLeft:  newH =  dy; newW = -dx; _candidateRect.move(dx, 0);  break;
    case wpBottomRight: newH =  dy; newW =  dx;                      break;
    default: return false;
    }

    // Clamp dimensions
    int maxW = windowServer->maximizedRect.width();
    int maxH = windowServer->maximizedRect.height();
    int mW = _candidateRect.width()  + newW;
    int mH = _candidateRect.height() + newH;
    mW = (mW < 100 ? 100 : mW > maxW ? maxW : mW);
    mH = (mH < 30  ? 30  : mH > maxH ? maxH : mH);
    _candidateRect.setwidth(mW);
    _candidateRect.setheight(mH);

    // Enqueue for compositor — applied once per frame
    windowServer->composer->requestResize(this, _candidateRect);
    return true;
}
```

Mouse release commits the final position:

```cpp
void Window::onClickUp(Gpoint point) {
    if (onMoveActive) {
        windowServer->composer->commitResize(this);  // apply without waiting
    }
    onMoveActive = false;
}
```

---

## Resize coalescing in the compositor

`requestResize` stores only the most recent candidate rect for each window. If multiple move events arrive between two frame ticks, only the last one is applied:

```cpp
void Composer::requestResize(Window* w, Grect rect) {
    PendingWindowChange* p = findPendingChange(w);
    if (p) { p->rect = rect; return; }  // overwrite; discard intermediate
    p = new PendingWindowChange{ w, rect };
    _pendingChanges.add(p);
}
```

`applyPendingChanges()` is called at the start of `buildFrame` (under `g_stateMutex`):

```cpp
void Composer::applyPendingChanges() {
    for (int i = 0; i < _pendingChanges.count(); i++) {
        PendingWindowChange* p = _pendingChanges.getItem(i);
        p->window->resizeWindow(p->rect);
        delete p;
    }
    _pendingChanges.clear();
}
```

---

## SHM resize handshake

When `resizeWindow` determines the new size differs from the current size, it starts a client-server round-trip to let the client reallocate its SHM canvas:

```
Server                                  Client
  │
  ├─ EVENT_RESIZE_REQUEST(wid, seq, w, h)──►
  │                                         allocate new SHM(w×h×4×2+16)
  │                                         render one frame at new size
  │◄── WINDOW_ACK_RESIZE(seq) ─────────────
  │
  ├─ apply new rect (width, height, drawRect)
  ├─ resize deco surface
  ├─ markDecoDirty
  ├─ invalidate old + new region
  └─ EVENT_SWAP_READY(wid) ───────────────►
                                           continue rendering on new surface
```

**Server side — `Window::resizeWindow`:**

```cpp
void Window::resizeWindow(Grect rect) {
    // Position-only change → apply immediately (no handshake needed)
    if (width == rect.width() && height == rect.height()) {
        Grect old = drawRect;
        drawRect = rect;
        markDecoDirty();
        windowServer->composer->invalidateRegion(old);
        windowServer->composer->invalidateWindow(this);
        return;
    }

    // Dimension change: start or update pending handshake
    _latestPendingRect = rect;
    if (_hasPending) return;        // request already in flight; latest stored

    _pendingRect = rect;
    _pendingSeq++;
    _hasPending = true;
    windowServer->resizeWindow(this);  // sends EVENT_RESIZE_REQUEST to client
}
```

**Server side — `Window::commitPending` (called on WINDOW_ACK_RESIZE):**

```cpp
void Window::commitPending(int seq) {
    if (!_hasPending || seq != _pendingSeq) return;  // stale ACK

    Grect old = drawRect;

    width  = _pendingRect.width();
    height = _pendingRect.height();
    frameRect.setwidth(width);
    frameRect.setheight(height);
    drawRect = _pendingRect;

    painter->canvas->resizeBitmap(width, height);  // resize server-side canvas
    windowServer->composer->resizeDecoSurface(wid, width,
        windowServer->composer->decoration()->titleHeight());

    markDecoDirty();
    windowServer->composer->invalidateRegion(old);
    windowServer->composer->invalidateWindow(this);
    windowServer->sendSwapReady(this);  // → EVENT_SWAP_READY

    _lastCommittedSeq = seq;
    _hasPending = false;

    // If more resizes arrived during the round-trip, dispatch next
    if (_latestPendingRect.width()  != width ||
        _latestPendingRect.height() != height) {
        _pendingRect = _latestPendingRect;
        _pendingSeq++;
        _hasPending = true;
        windowServer->resizeWindow(this);
    }
}
```

**Pending state fields:**

| Field | Purpose |
|---|---|
| `_pendingRect` | Geometry sent in the in-flight `EVENT_RESIZE_REQUEST` |
| `_latestPendingRect` | Most recent candidate (may be ahead of `_pendingRect` during fast drag) |
| `_pendingSeq` | Monotonically increasing sequence number |
| `_lastCommittedSeq` | Last sequence confirmed by client |
| `_hasPending` | True while a request is in flight (rate-limiter) |

The sequence number prevents a stale `WINDOW_ACK_RESIZE` (from a cancelled resize) from being applied to a later one.

---

## Wire protocol messages

```cpp
// SERVER → CLIENT
// esEvent(eventHandle, EVENT_RESIZE_REQUEST, wid, sharedPtr) + SurfaceGeometry
struct SurfaceGeometry {
    int width;
    int height;
    int stride;
    int seq;    // must be echoed in WINDOW_ACK_RESIZE
};

// CLIENT → SERVER
// csCommandObject(handle, WindowCommandHeader{WINDOW_ACK_RESIZE}) + int seq

// SERVER → CLIENT (after commitPending)
// esEvent(eventHandle, EVENT_SWAP_READY, wid, 0)
```

---

## Client-side resize flow

```cpp
// In the client event loop:
int cmd, p1, p2;
while (client.recvServerMsg(&cmd, &p1, &p2)) {
    if (cmd == EVENT_RESIZE_REQUEST) {
        SurfaceGeometry geom;
        client.recvSurfaceGeometry(&geom);

        // 1. Allocate new SHM for geom.width × geom.height
        // 2. Render one frame into the new back slot
        client.sendResizeCommit(wid, geom.seq);  // → WINDOW_ACK_RESIZE
    }
    if (cmd == EVENT_SWAP_READY) {
        // Server applied the new surface — safe to continue
    }
}
```

The client must respond to every `EVENT_RESIZE_REQUEST` even if it does not want to change size, because the server blocks further resizes until it receives the ACK.

---

## Maximize and restore

Maximize is a resize to the full screen rectangle. The window saves its pre-maximize geometry for restore:

```cpp
void Window::maximized() {
    beforeSize  = drawRect;
    windowState = wtMaximized;
    resizeWindow(windowServer->maximizedRect);  // triggers ACK flow
}

void Window::restore() {
    windowState = wtNormal;
    resizeWindow(beforeSize);                   // restore saved rect

    // Damage areas exposed by shrinking from maximized
    Grect exposed[4];
    int n = beforeSize.subtract(windowServer->maximizedRect, exposed);
    for (int i = 0; i < n; i++)
        windowServer->composer->drawRectIntersect(exposed[i]);
}
```

`Window::activeShape()` switches between the rounded and rectangular shape automatically when `windowState` changes, so the compositor applies the correct per-pixel mask on the very next frame.
