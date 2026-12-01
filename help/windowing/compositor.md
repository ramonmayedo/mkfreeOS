# Compositor — render pipeline

**Files:** `src/windowing/core/server/Composer/`

---

## Overview

The compositor runs in its own thread at a fixed 60 Hz cadence. Each tick calls `Composer::present()`, which executes three sequential phases:

```
present()
  │
  ├─ Phase 1 — buildFrame()   ← under g_stateMutex  (~1–2 ms)
  │    snapshot visual state, repaint dirty decorations
  │
  ├─ Phase 2 — render()       ← lock-free
  │    blit pixels to backbuffer
  │
  └─ Phase 3 — present()      ← lock-free
       ioctl(VIDEO_PAINT_AREA) per damage rect
```

The lock is held only during `buildFrame`. Pixel blitting and hardware submission run without it, so event dispatch and client reader threads proceed concurrently during the render.

**Render thread loop** (`src/userland/gui/windowserver/main.cpp`):

```cpp
void* renderThread(void*) {
    do {
        windowServer->composer->present();
        msleep(16);    // ≈ 60 Hz, software cadence — no hardware vsync
    } while (1);
}
```

---

## Phase 1 — buildFrame (under g_stateMutex)

```cpp
void Composer::buildFrame(RenderFrame& out) {
    if (_frameHook) _frameHook->onBeforeBuildFrame();  // drain pending resizes
    applyPendingChanges();

    // Flush drag damage: union of old + new rect
    if (_pendingDragFrame) {
        pushDamage(_pendingDragOldRect | _pendingDragFrame->drawRect);
        _pendingDragFrame = 0;
    }

    // Snapshot cursor
    out.cursor = _cursorLayer->snapshot();
    pushDamage(_lastCursorRect);
    pushDamage(out.cursor.rect);
    _lastCursorRect = out.cursor.rect;
    out.damage.swap(_damage);

    // Build RenderWindow array by walking IWindowStack z-order
    for (int i = 0; i < _stack->count(); i++) {
        Frame* f      = _stack->getFrame(i);
        RenderWindow& rw = out.windows[out.windowCount++];
        rw.type          = f->frameType;
        rw.drawRect      = f->drawRect;

        if (f->frameType == ftWindow && f->shmBase()) {
            // SHM double-buffer: read active front slot
            const ShmWindowHeader* hdr = (const ShmWindowHeader*) f->shmBase();
            int front = hdr->front;
            rw.contentPixels = (const int*)(
                f->shmBase() + sizeof(ShmWindowHeader) + front * hdr->slotBytes);
        } else {
            rw.contentPixels = (const int*) f->painter->canvas->data();
        }

        if (f->frameType == ftWindow) {
            Window* w = (Window*) f;
            RenderSurface* ds = _windowLayer->getDecoSurface(w->wid);
            if (ds) {
                if (w->decoDirty()) {              // repaint if caption/state changed
                    _windowLayer->decoration()->paint(ds->painter(), w);
                    w->clearDecoDirty();
                }
                ds->acquire();       // refcount++ → safe across unlock
                rw.decoration = ds;  // ~RenderWindow calls release()
            }
            rw.renderMode = w->renderMode();
            rw.opacity    = w->opacity();
            rw.shape      = w->activeShape();
        }
    }
}
```

**What buildFrame decides:**
- Which damage rects to process this tick
- Which decoration surfaces need a repaint (deferred — painted here, not on every command)
- Which SHM slot is the active front buffer for each window
- The render mode (opaque fast-copy vs. per-pixel alpha blend) and shape mask per window

---

## Phase 2 — render (lock-free)

```cpp
void Composer::render(const RenderFrame& frame) {
    for (int i = 0; i < frame.damage.count(); i++) {
        Grect rect = frame.damage.get(i);
        for (int j = 0; j < frame.windowCount; j++) {
            const RenderWindow& rw = frame.windows[j];
            if (!rw.drawRect.intersects(rect)) continue;
            switch (rw.type) {
            case ftDesktop: _desktopLayer->composeDesktop(rw, buffer, destStride, rect); break;
            case ftWindow:  _windowLayer->composeWindow(rw, buffer, destStride, rect);  break;
            case ftMenu:    _menuLayer->composeMenu(rw, buffer, destStride, rect);       break;
            case ftOverlay: _overlayLayer->composeOverlay(rw, buffer, destStride, rect); break;
            default:        composeBitmap(rw, rect);  // ftToolBar
            }
        }
        _cursorLayer->blend(buffer, destStride, rect, frame.cursor);  // always last
    }
}
```

Compositing order per damage rect (bottom to top):

| Order | Frame type | Layer | Notes |
|---|---|---|---|
| 1 | `ftDesktop` | `DesktopComposer` | Wallpaper — always at the bottom |
| 2 | `ftWindow` | `WindowComposer` | Client windows + decorations |
| 3 | `ftMenu` | `MenuComposer` | Context/right-click menus |
| 4 | `ftToolBar` | `composeBitmap` | System taskbar |
| 5 | `ftOverlay` | `OverlayComposer` | Transient popups, previews |
| 6 | cursor | `CursorLayer::blend` | Always on top, every rect |

---

## Phase 3 — present to hardware

For each damage rect, one `ioctl` submits the region to the kernel video driver:

```cpp
void PrimaryVideoOutput::present(int* buffer, Grect area, int srcStride) {
    SvideoArea sva;
    sva.area      = buffer;
    sva.left      = area.left();   sva.top    = area.top();
    sva.width     = area.width();  sva.height = area.height();
    sva.trueLeft  = area.left();   sva.trueTop    = area.top();
    sva.trueWidth = srcStride;     sva.trueHeight = area.height();
    ioctl(_fd, VIDEO_PAINT_AREA, &sva);
}
```

---

## RenderFrame snapshot

`buildFrame` populates a `RenderFrame` on the stack. It lives through `render` and is destroyed at the end of `present()`, releasing all acquired decoration surfaces.

```cpp
struct RenderFrame {
    static const int MAX_WINDOWS = 64;
    RenderWindow windows[MAX_WINDOWS];
    int          windowCount;
    CursorState  cursor;
    DamageRegion damage;
};

struct RenderWindow {
    eFrameType        type;
    Grect             drawRect;
    const int*        contentPixels;   // SHM slot or painter canvas
    int               contentStride;   // ints per row
    RenderSurface*    decoration;      // refcounted; null for non-windows
    eWindowRenderMode renderMode;      // wrOpaque | wrAlpha
    int               opacity;         // 0–255
    IWindowShape*     shape;           // per-pixel mask (null = rectangular)
};
```

---

## Window composition detail — WindowComposer

`WindowComposer` owns all decoration surfaces (`RenderSurface* _decoTable[512]`, keyed by `wid`) and the `DecorationRenderer`. When compositing a window:

1. Clip content pixels to the intersection of `drawRect` and the damage rect
2. If `renderMode == wrOpaque`: fast `memcpy` row-by-row
3. If `renderMode == wrAlpha`: per-pixel blend using `opacity` and `shape->test(x, y)`
4. Overlay the decoration surface (title bar, borders, buttons) on top of content

The decoration surface has the same dimensions as the frame rectangle. Content starts at `contentInsets()` (left, top, right, bottom) below the title bar.

---

## Decoration rendering

`DecorationRenderer` paints and hit-tests title bars and buttons. It is called only when `Window::decoDirty()` is true — that flag is set whenever caption, icon, state (maximized/minimized), or focus changes.

```cpp
class DecorationRenderer {
    void          paint(GcanvasPainter* dst, IServerWindowDecoration* info);
    DecoHitAction hitTest(IServerWindowDecoration* info, Gpoint localPoint);
    IWindowShape* windowShape();   // rounded corners (normal state)
    IWindowShape* rectShape();     // rectangular (maximized state)
    int           titleHeight() const;
    Gpadding      contentInsets() const;
};

enum DecoHitAction { DH_NONE, DH_TITLE_DRAG, DH_CLOSE, DH_MAXIMIZE, DH_MINIMIZE };
```

The window implements `IServerWindowDecoration` to provide the renderer with its current state:

```cpp
class Window : public Frame, public IServerWindowDecoration {
    int         frameWidth()  const override { return width; }
    const char* title()       const override { return caption.c_str(); }
    const char* icon()        const override { return iconPath.c_str(); }
    bool        isMaximized() const override { return windowState == wtMaximized; }
    bool        hasTitleBar() const override { return drawTitleBar; }
};
```

---

## RenderSurface — refcounted decoration buffer

`RenderSurface` wraps a `GcanvasPainter` with a mutex-protected reference count so a surface can be destroyed safely even if `buildFrame` is in flight.

```cpp
class RenderSurface {
    void acquire();   // refcount++
    void release();   // refcount--; deletes self when it reaches 0
    GcanvasPainter* painter() const;
};
```

Lifecycle:
- **Created** in `WindowService::createWindow` (refcount = 1)
- **acquired** in `buildFrame` before the lock is released (refcount = 2)
- **released** in `~RenderWindow` after `render()` finishes (refcount = 1)
- **destroyed** via `WindowService::closeWindow` → `release()` → refcount → 0

---

## Damage region

**File:** `src/userland/libraries/libgui/basics/damageregion.h`

```cpp
class DamageRegion {
    void  add(const Grect& r);           // union-merge with existing rects
    void  collapseTo(const Grect& r);    // force single rect (overflow safety)
    void  swap(DamageRegion& other);     // O(N) transfer; source becomes empty
    bool  empty() const;
    int   count() const;
    Grect get(int i) const;
    Grect boundingBox() const;
private:
    static const int MAX_RECTS = 32;
    Grect _rects[MAX_RECTS];
    int   _count;
};
```

When `count` reaches 32, the region collapses to the screen bounding box to prevent fragmentation.

**Sources of damage:**

| Source | Method | When |
|---|---|---|
| Client paint | `csInvalidateRect` → `Composer::drawWindow` | App finishes rendering a frame |
| Cursor move | `buildFrame` pushes old + new cursor rect | Every mouse move |
| Window drag | `Composer::requestDragDamage` → flushed in `buildFrame` | Mouse drag |
| Window resize | `Composer::requestResize` → `applyPendingChanges` | Resize commit |
| Focus change | `WindowManager::activate` → `invalidateWindow` | Click, keyboard focus |

**Drag coalescing** — multiple move events before the next frame are merged into a single union of the original and final rects:

```cpp
void Composer::requestDragDamage(Frame* w, Grect oldRect) {
    if (_pendingDragFrame == 0) {
        _pendingDragFrame   = w;
        _pendingDragOldRect = oldRect;  // capture the original position only
    } else if (_pendingDragFrame == w) {
        // Same window: preserve original, discard intermediate rects
    } else {
        pushDamage(_pendingDragOldRect | _pendingDragFrame->drawRect);
        _pendingDragFrame   = w;
        _pendingDragOldRect = oldRect;
    }
}
```

---

## Window shapes — per-pixel alpha mask

Each window has two `IWindowShape*` pointers injected at creation time:

```cpp
IWindowShape* Window::activeShape() const {
    return (windowState == wtMaximized) ? _rectShape : _shape;
}
```

| State | Shape | Effect |
|---|---|---|
| Normal | `RoundWindowShape` | Rounded corners excluded from blend |
| Maximized | `RectWindowShape` | Full rectangular blit (faster) |

Both shapes are owned by `DecorationRenderer` and shared across all windows.

---

## Locking model summary

```
renderThread                EventDispatcher             clientReaderThread
─────────────               ───────────────             ──────────────────
present():
  lock(g_stateMutex)
  buildFrame()              blocked on lock
  unlock()
  render()                  lock() → dispatch() → unlock()
  ioctl(present)
  msleep(16ms)                                          push(eventQueue)
```

The lock is held for `buildFrame` only — roughly 1–2 ms per tick. `render` and `ioctl` calls run unlocked and do not block event processing.
