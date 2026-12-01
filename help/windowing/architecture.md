# Architecture — client/server model

## Overview

The window server is an ordinary userspace process. It has no special kernel privileges; it uses the same syscalls as any other process. Any process that wants to display a window connects to `/svc/windowserver` over an AF_LOCAL socket, performs a handshake, and from that point on sends commands and receives events over that connection.

Pixel data is never sent over the socket. Instead, the client allocates a System V shared-memory segment, writes ARGB pixels into it, and notifies the server when a frame is ready. The server maps the same segment and reads from it during composition.

---

## Object model

Every resource on the server is a reference-counted `IServerObject`. All objects belonging to one client live in that client's `HandleTable`. When the connection drops, `closeAll()` releases every object automatically.

**File:** `src/windowing/core/server/HandleTable/HandleTable.h`

```cpp
class HandleTable {
    int            addAuto(IServerObject* obj); // assigns handle >= 0x10000
    IServerObject* get(int handle) const;
    void           close(int handle);
    void           closeAll();   // called on disconnect
};
```

Object types:

| Type | Server class | Purpose |
|---|---|---|
| `OBJECT_WINDOW` | `WindowObject` → `Window` | Drawing canvas + decoration |
| `OBJECT_TIMER` | `TimerObject` | Periodic or one-shot timer |
| `OBJECT_CLIPBOARD` | `ClipboardObject` | Per-client clipboard slot |
| `OBJECT_EVENT_QUEUE` | `EventObject` | Unified server→client event channel |
| `OBJECT_DEBUG_SUBSCRIPTION` | `DebugSubObject` | Subscribe to kernel debug events |
| `OBJECT_DEBUG_BUFFER` | `SharedMemoryObject` | SHM ring for debug output |

The handshake pre-creates an `EventObject` and a `ClipboardObject` for the connection and returns their handles. All subsequent events (mouse, keyboard, resize, timer, clipboard) arrive on the `EventObject` handle.

---

## Shared-memory canvas

**File:** `src/windowing/protocol/mkfreewire.h`

Each window has its own SHM segment. The client creates it (`shmget` + `shmat`), passes the key to the server in `CreateWindowPayload`, and the server attaches to it. The segment layout is fixed:

```
SHM base
  ┌────────────────────────────────┐  offset 0
  │  ShmWindowHeader  (16 bytes)  │
  │   volatile int front;         │  active slot index — 0 or 1
  │   int slotBytes;              │  width × height × 4
  │   int _pad[2];                │
  ├────────────────────────────────┤  offset 16
  │  Slot 0  — ARGB8888 pixels    │  slotBytes bytes
  ├────────────────────────────────┤  offset 16 + slotBytes
  │  Slot 1  — ARGB8888 pixels    │  slotBytes bytes
  └────────────────────────────────┘
```

`slotBytes = width × height × 4`. Both slots are always present; `front` selects which one the compositor reads.

---

## Double-buffer swap protocol

**Normal frame (no resize):**
```
1. Client writes pixels into slot[1 - front]  (the inactive slot)
2. Client sends WINDOW_SWAP_BUFFER command
3. Server: front ^= 1
4. Compositor reads slot[front] on next vsync
```

**Resize:**
```
1. Server sends EVENT_RESIZE_REQUEST{wid, SurfaceGeometry{w, h, stride, seq}}
2. Client allocates a new SHM segment for the new size
3. Client renders into new slot, sends WINDOW_ACK_RESIZE{seq}
4. Server matches seq → commits new geometry → sends EVENT_SWAP_READY{wid}
5. Client receives EVENT_SWAP_READY → continues on the new surface
```

The sequence number prevents a stale ACK from a previous resize from being applied to a later one.

---

## Input pipeline — EventServer

**File:** `src/userland/gui/windowserver/EventServer.h`

Hardware input arrives through two device file descriptors. `EventServer` owns them and spawns one thread per input source:

```cpp
class EventServer {
public:
    int         mouseFd;      // fd to dev/input/mouse0
    int         keyboardFd;   // fd to dev/input/keyboard0
    EventQueue* eventQueue;   // shared with WindowServer main loop
};

void* mouseThread   (void*);  // reads mouse packets → pushes MouseEvent*
void* keyboardThread(void*);  // reads key packets  → pushes KeyEvent*
```

Both threads call `eventQueue->push()` which is thread-safe (semaphore-guarded). The main event loop calls `eventQueue->popBlocking()` and dispatches the resulting `IEvent*` to `WindowServer::dispatch()`.

This component is **not** behind an interface — it opens the device fds directly. When porting, replace `EventServer` with an equivalent that pushes `MouseEvent` and `KeyEvent` objects into the same `EventQueue`.

---

## Video output — PrimaryVideoOutput

**File:** `src/userland/gui/windowserver/PrimaryVideoOutput.h`

The compositor writes the final composited frame to the screen through `IVideoOutput`:

```cpp
class IVideoOutput {
public:
    virtual bool setMode(int width, int height, int bpp)         = 0;
    virtual void present(int* buffer, Grect area, int srcStride) = 0;
};
```

The mkfreeOS implementation opens `dev/video/primary0` and uses two ioctls:

```cpp
class PrimaryVideoOutput : public IVideoOutput {
public:
    PrimaryVideoOutput();   // open("dev/video/primary0")
    bool setMode(int width, int height, int bpp) override;
    // → ioctl(_fd, VIDEO_SET_MODE, &VideoMode{width, height, bpp})
    void present(int* buffer, Grect area, int srcStride) override;
    // → ioctl(_fd, VIDEO_PAINT_AREA, &SvideoArea{buffer, area, srcStride})
private:
    int _fd;
};
```

On another OS, implement `IVideoOutput` using whatever framebuffer or display API is available (DRM/KMS, Win32 GDI, SDL surface, etc.). The compositor calls only `setMode()` and `present()`.

---

## Server class map

**Files:** `src/windowing/core/server/Services/`

```
WindowServer          — event loop coordinator; dispatches IEvent* to handlers
  ├─ WindowService    — application layer: createWindow, show, resize, caption, opacity
  │   └─ Window       — per-window state (rect, style, state, wid, clientFd, opacity)
  ├─ ClientConnection — per-fd pool; each Connection has its own OutputQueue
  │   └─ OutputQueue  — thread-safe queue drained by a dedicated writer thread
  ├─ Composer         — walks Frame list → blends SHM slots → calls IVideoOutput::present()
  ├─ WindowManager    — focus, z-order, decoration hit-testing, move/resize drag
  ├─ OverlayManager   — system overlays (taskbar, cursor sprite)
  ├─ EventQueue       — IEvent* FIFO; popBlocking() drives the main dispatch loop
  └─ TimerServer      — fires EVENT_TIMER events at requested intervals
```

**Threading model:**
```
main thread          — EventQueue::popBlocking() → WindowServer::dispatch()
reader thread        — one per client; reads socket → pushes CommandEvent to EventQueue
writer thread        — one per client; drains OutputQueue → sends to socket
mouseThread          — reads mouseFd → pushes MouseEvent to EventQueue
keyboardThread       — reads keyboardFd → pushes KeyEvent to EventQueue
```

Each client connection runs its own writer thread that drains `OutputQueue`. This ensures one slow or disconnected client cannot block event delivery to other clients.

**Window state enums** (`src/windowing/core/server/Services/windows/Window.h`):

```cpp
enum eWindowStyle      { wsNormal, wsBack, wsTop };
enum eWindowState      { wtNormal, wtMinimized, wtMaximized };
enum eWindowRenderMode { wrOpaque, wrAlpha };  // wrAlpha respects the opacity field
```

---

## Client class map

**Files:** `src/windowing/core/client/`

```
GClient (facade)                      src/userland/gui/client/GClient/GClient.h
  └─ CClient (all logic)              src/windowing/core/client/CClient/CClient.h
       ├─ IClientTransport            socket send/recv
       ├─ IClientShmService           shmget / shmat
       └─ IClientRuntime              thread spawn, task queue
```

**Key `CClient` methods:**

```cpp
// Lifecycle
WindowHandle createWindow(Grect rect);  // WindowHandle{ wid, ISurface* }
void         destroyWindow(int wid);
void         show(int wid);

// Rendering
void invalidate(int wid, Grect& rect);
void swapBuffer(int wid);               // commit back slot → flip front

// Properties
void setCaption(int wid, const char* caption);
void setOpacity(int wid, int opacity);  // 0–255

// Events
bool recvServerMsg(int* cmd, int* p1, int* p2);
bool recvSurfaceGeometry(SurfaceGeometry* geom);  // called after RESIZE_REQUEST

// Resize ACK
void sendResizeCommit(int wid, int seq);

// Timers
int  createTimer(int wid, int intervalMs, bool periodic);
void destroyTimer(int timerId);
```

**`CWindow` helper** (`src/windowing/core/client/ClientObjects/CWindow.h`):

```cpp
class CWindow {
    CWindow(int x, int y, int width, int height);
    void attach(CClient* client);   // sends createWindow, stores wid and surface
    void show();
    void setCaption(const char* c);
    int      wid;
    ISurface* surface() const;      // double-buffered WindowSurface
};
```

**Minimal application skeleton:**

```cpp
GClient client;

auto wh = client.createWindow({100, 100, 800, 600});
client.setCaption(wh.wid, "Hello");
client.show(wh.wid);

// Render one frame
int* pixels = (int*) wh.surface->data();
// ... write ARGB pixels ...
client.invalidate(wh.wid, {0, 0, 800, 600});

// Event loop
int cmd, p1, p2;
while (client.recvServerMsg(&cmd, &p1, &p2)) {
    if (cmd == EVENT_WINDOW_CLOSED) break;
    if (cmd == EVENT_KEY_DOWN)      { /* p1 = codepoint */ }
    if (cmd == EVENT_RESIZE_REQUEST) {
        SurfaceGeometry geom;
        client.recvSurfaceGeometry(&geom);
        // re-render at geom.width × geom.height
        client.sendResizeCommit(wh.wid, geom.seq);
    }
}
```
