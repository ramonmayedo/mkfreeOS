# Wire protocol

**Primary file:** `src/windowing/protocol/mkfreewire.h`
**Commands file:** `src/windowing/protocol/commands.h`

---

## Message envelope

Every message on the socket begins with this fixed-size header:

```cpp
struct mkfree_msg {
    long mtype;      // command id — eCommandServer or eEventKind
    int  parameter1; // p1 — meaning depends on mtype
    int  parameter2; // p2 — meaning depends on mtype / payload size
};
```

Variable-length payloads follow the envelope immediately in the stream. When `parameter2` holds a byte count, the receiver reads `sizeof(mkfree_msg)` first, then reads `parameter2` additional bytes.

---

## Commands (`eCommandServer`)

| Constant | Direction | p1 | p2 | Payload |
|---|---|---|---|---|
| `csCreateConnection` | C→S | — | sizeof(HandshakeFlags) | `HandshakeFlags` |
| `csCreateObject` | C→S | `eObjectType` | payload size | object-specific struct |
| `csDestroyObject` | C→S | handle | 0 | — |
| `csCommandObject` | C→S | handle | payload size | `WindowCommandHeader` + data |
| `csInvalidateRect` | C→S | wid | 0 | `Grect` (4 ints) |
| `csInvalidateRects` | C→S | wid | count | `Grect[count]` |
| `csWake` | S→C | 0 | 0 | — |
| `esObjectCreated` | S→C | handle | extra size | object-specific reply |
| `esEvent` | S→C | eventHandle | payload size | `EventHeader` + optional extra |

---

## Handshake

Sent immediately after connecting, before any other command.

```cpp
struct HandshakeFlags {
    unsigned int flags;  // HS_WANT_DEBUG_SUB = 1 << 0
};

struct HandshakeReply {
    int eventHandle;    // EventObject handle — receives all server events
    int clipboardHandle;
    int debugSubHandle; // -1 if HS_WANT_DEBUG_SUB not set
    int screenWidth;
    int screenHeight;
};
```

Sequence:
```
Client: csCreateConnection(p2=sizeof(HandshakeFlags)) + HandshakeFlags
Server: esObjectCreated(p1=0, p2=sizeof(HandshakeReply)) + HandshakeReply
```

---

## Object types

```cpp
enum eObjectType {
    OBJECT_WINDOW             = 1,
    OBJECT_TIMER              = 2,
    OBJECT_CLIPBOARD          = 3,
    OBJECT_DEBUG_SUBSCRIPTION = 4,
    OBJECT_EVENT_QUEUE        = 5,
    OBJECT_DEBUG_BUFFER       = 6
};
```

### Window creation

```cpp
// C→S payload for csCreateObject(OBJECT_WINDOW)
struct CreateWindowPayload {
    int x, y, w, h;  // requested client area
    int keyShared;    // shmget key of segment the client created
    int shmBytes;     // total segment size
};

// S→C extra for esObjectCreated reply
struct WindowCreatedPayload {
    int sharedPtr;    // server's mapped address (compositor internal)
    int usableWidth;  // actual drawable area after decoration
    int usableHeight;
    int stride;       // ints per row in the ARGB bitmap
};
```

### Timer creation

```cpp
// C→S payload for csCreateObject(OBJECT_TIMER)
struct CreateTimerPayload {
    int wid;
    int intervalMs;
    int periodic;   // 0 = one-shot, 1 = periodic
};
```

---

## Window commands (`eWindowOpcode`)

Sent as `csCommandObject(handle, WindowCommandHeader + optional data)`.

```cpp
struct WindowCommandHeader {
    int opcode;  // eWindowOpcode
};

enum eWindowOpcode {
    WINDOW_SHOW         = 1,  // no data — make window visible
    WINDOW_RESIZE       = 2,  // no data — server recomputes geometry
    WINDOW_ACK_RESIZE   = 3,  // data: int seq
    WINDOW_SET_OPACITY  = 4,  // data: int (0–255)
    WINDOW_SET_CAPTION  = 5,  // data: text bytes (not null-terminated)
    WINDOW_SET_ICON     = 6,  // data: path string
    WINDOW_SWAP_BUFFER  = 7   // no data — commit back slot as new front
};
```

---

## Clipboard commands (`eClipboardOpcode`)

```cpp
enum eClipboardOpcode {
    CLIPBOARD_CLAIM   = 1,  // payload: int wid, int shmkey, int len
    CLIPBOARD_REQUEST = 2   // payload: int requester_wid
};
```

Only one client owns the clipboard at a time. `CLIPBOARD_CLAIM` transfers ownership. When the owner loses it, it receives `EVENT_CLIPBOARD_LOST`.

---

## Events (`eEventKind`)

All server→client events arrive as `esEvent(p1=eventHandle, p2=payloadSize)` followed by an `EventHeader` and optional extra bytes.

```cpp
struct EventHeader {
    int kind;  // eEventKind
    int p1;
    int p2;
};
```

| `eEventKind` | Value | p1 | p2 | Extra |
|---|---|---|---|---|
| `EVENT_CLICK_DOWN` | `0x100` | x | y | — |
| `EVENT_CLICK_UP` | `0x101` | x | y | — |
| `EVENT_MOUSE_MOVE` | `0x102` | x | y | — |
| `EVENT_MOUSE_WHEEL` | `0x103` | dz | 0 | — |
| `EVENT_KEY_DOWN` | `0x104` | codepoint | (keycode<<16)\|(mods) | — |
| `EVENT_KEY_UP` | `0x105` | codepoint | (keycode<<16)\|(mods) | — |
| `EVENT_WAKE` | `0x106` | 0 | 0 | — |
| `EVENT_RESIZE_REQUEST` | `0x107` | wid | sharedPtr | `SurfaceGeometry` (16 B) |
| `EVENT_CLIPBOARD_DATA` | `0x108` | shmkey | len | — |
| `EVENT_CLIPBOARD_LOST` | `0x109` | 0 | 0 | — |
| `EVENT_DEBUG_BUFFER_ADD` | `0x10A` | shmkey | capacity | slotSize + producer_pid |
| `EVENT_DEBUG_BUFFER_REMOVE` | `0x10B` | shmkey | 0 | — |
| `EVENT_DEBUG_TICK` | `0x10C` | shmkey | 0 | — |
| `EVENT_TIMER` | `0x10D` | timerId | 0 | — |
| `EVENT_WINDOW_CLOSED` | `0x10E` | wid | 0 | — |
| `EVENT_SWAP_READY` | `0x10F` | wid | 0 | — |

**`EVENT_RESIZE_REQUEST` extra payload:**

```cpp
struct SurfaceGeometry {
    int width;
    int height;
    int stride;
    int seq;   // monotonic per-window — must be echoed in WINDOW_ACK_RESIZE
};
```

**`EVENT_WINDOW_CLOSED`**: the server has destroyed the window. The client must call `exit()` or stop using the handle.

**`EVENT_SWAP_READY`**: the server has applied a pending resize. The client can now render on the new surface.

---

## Full message flow — window lifecycle

```
Client                                       Server
  connect()
  ──────── csCreateConnection ─────────────►
           HandshakeFlags{flags}
  ◄─────── esObjectCreated ─────────────────
           HandshakeReply{eventHandle, clipboardHandle, w, h}

  ── shmget(key, W*H*4*2+16) ──────────────► (client creates SHM segment)

  ──────── csCreateObject(WINDOW) ─────────►
           CreateWindowPayload{x,y,w,h, key, shmBytes}
  ◄─────── esObjectCreated ─────────────────
           WindowCreatedPayload{sharedPtr, usableW, usableH, stride}

  ──────── csCommandObject(WINDOW_SHOW) ───►
                                             window appears on screen

  [render loop]
  write pixels → slot[1-front]
  ──────── csCommandObject(WINDOW_SWAP_BUFFER)►
                                             front ^= 1  → compositor reads new frame

  [resize]
  ◄─────── esEvent(eventHandle, RESIZE_REQUEST, SurfaceGeometry{w,h,stride,seq})
  shmget new segment, render at new size
  ──────── csCommandObject(WINDOW_ACK_RESIZE, seq)►
  ◄─────── esEvent(eventHandle, SWAP_READY, wid)
  continue on new surface

  [close]
  ◄─────── esEvent(eventHandle, WINDOW_CLOSED, wid)
  exit()
```
