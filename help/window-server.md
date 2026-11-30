# Window Server Protocol

The window server runs as a user-space process (`server.elf`). Clients connect to it via AF_LOCAL sockets. All communication uses the `mkfree_msg` envelope over the socket.

**Files:** `src/windowing/protocol/`, `src/userland/gui/windowserver/`, `src/userland/gui/client/`

---

## Wire format

**File:** `src/windowing/protocol/mkfreewire.h`

```cpp
struct mkfree_msg {
    long mtype;         // eObjectType or eEventKind command
    int  sender_pid;
    int  parameter1;    // opcode-specific
    int  parameter2;    // opcode-specific
};
```

---

## Object types

```cpp
enum eObjectType {
    OBJECT_WINDOW             = 1,  // client drawing canvas
    OBJECT_TIMER              = 2,  // server-side periodic timer
    OBJECT_CLIPBOARD          = 3,  // per-client clipboard slot
    OBJECT_DEBUG_SUBSCRIPTION = 4,  // subscribe to debug events
    OBJECT_EVENT_QUEUE        = 5,  // unified event delivery handle
    OBJECT_DEBUG_BUFFER       = 6,  // SHM ring for debug output
};
```

---

## Connection handshake

```
Client → Server:  csCreateConnection
  parameter1 = HandshakeFlags (e.g. WANT_DEBUG_SUB)

Server → Client:  esConnectionAck
  HandshakeReply {
    int eventHandle;        // always valid — primary event queue
    int clipboardHandle;    // always valid
    int debugSubHandle;     // -1 if not requested
    int screenWidth;
    int screenHeight;
  }
```

After the handshake the client holds handles for its event queue and clipboard. All subsequent events arrive on `eventHandle`.

---

## Event kinds

**File:** `src/windowing/protocol/mkfreewire.h`

| Constant | Value | p1 | p2 |
|---|---|---|---|
| `EVENT_CLICK_DOWN` | `0x100` | x | y |
| `EVENT_CLICK_UP` | `0x101` | x | y |
| `EVENT_MOUSE_MOVE` | `0x102` | x | y |
| `EVENT_KEY_DOWN` | `0x104` | codepoint | (keycode << 16) \| mods |
| `EVENT_RESIZE_REQUEST` | `0x107` | window id | SHM addr (after server attach) |
| `EVENT_WINDOW_CLOSED` | `0x10E` | — | — |
| `EVENT_TIMER` | `0x10D` | timer id | — |
| `EVENT_SWAP_READY` | `0x10F` | — | — |

`EVENT_MOUSE_MOVE` is the hot path — it fires at ~60 Hz during dragging and is kept as small as possible (8 bytes payload in `mkfree_msg`).

---

## Window canvas — shared memory layout

Each window's pixel buffer lives in a shared memory region. The server and client both map it; the client writes pixels and the server composites them.

```
┌─────────────────────────────┐  ← SHM base address
│      ShmWindowHeader        │  (16 bytes)
│  volatile int front;        │  active slot index (0 or 1)
│  int slotBytes;             │  screenW × screenH × 4 (ARGB)
│  int _pad[2];               │
├─────────────────────────────┤
│  Slot 0  (slotBytes bytes)  │  ARGB pixel data
├─────────────────────────────┤
│  Slot 1  (slotBytes bytes)  │  ARGB pixel data (back buffer)
└─────────────────────────────┘
```

**Normal rendering:**
1. Client writes pixels into `slot[front]`.
2. Server reads from `slot[front]` to composite.

**Resize / double-buffer swap:**
1. Client receives `EVENT_RESIZE_REQUEST` with new dimensions.
2. Client writes new pixels into `slot[1 - front]` (the inactive slot).
3. Client sends `WINDOW_SWAP_BUFFER` command.
4. Server flips `front = 1 - front`.
5. Server sends `EVENT_SWAP_READY` to client.
6. Client continues writing to the now-inactive slot.

---

## Window commands

```cpp
enum eWindowOpcode {
    WINDOW_SHOW        = 1,
    WINDOW_RESIZE      = 2,
    WINDOW_SET_OPACITY = 4,
    WINDOW_SET_CAPTION = 5,
    WINDOW_SWAP_BUFFER = 7,
};
```

Sent as `csCommandObject` with `parameter1 = window handle`, `parameter2 = opcode`.

---

## Clipboard

```cpp
enum eClipboardOpcode {
    CLIPBOARD_CLAIM   = 1,  // owner: p1=wid, p2=shmkey+len
    CLIPBOARD_REQUEST = 2,  // requester: p1=requester_wid
};
```

Only one client owns the clipboard at a time. `CLIPBOARD_CLAIM` transfers ownership. `CLIPBOARD_REQUEST` asks the current owner to send its data.

---

## Client library

**File:** `src/userland/gui/client/` and `src/userland/libraries/libgui/`

`GClient` handles the connection lifecycle and message dispatch. `libgui` provides higher-level components (`GWindow`, `GButton`, `GListView`, `GScrollBar`, etc.) built on top of `GClient`.

Application entry point:

```cpp
int main() {
    GClient client;
    client.connect();

    GWindow* win = client.createWindow(800, 600, "My App");
    win->onKeyDown = [](int key) { /* … */ };
    win->onMouseClick = [](int x, int y) { /* … */ };

    client.run();  // event loop
}
```
