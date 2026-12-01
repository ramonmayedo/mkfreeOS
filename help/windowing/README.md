# Windowing subsystem

![Windowing architecture](windowing-architecture.svg)

mkfreeOS includes a userspace window server and a matching client library. The two sides communicate over a single AF_LOCAL socket; pixels never cross the socket — they travel through a System V shared-memory region that both processes map.

The subsystem is structured so that the transport, the protocol, and the compositor are independent layers. Replacing the AF_LOCAL transport with a TCP socket, a pipe, or any other byte stream requires touching only one implementation class and no protocol or rendering code.

```
 ┌───────────────────────────────────────────────────────────────┐
 │   Client process  (GClient / CClient + CWindow)              │
 │   renders ARGB pixels → SHM back slot                        │
 └───────────────┬───────────────────────────┬──────────────────┘
   AF_LOCAL socket│ commands & events         │ System V SHM
   (IClientTransport)                   (IClientShmService)
 ┌───────────────▼───────────────────────────▼──────────────────┐
 │   Window server  (/svc/windowserver)                         │
 │   WindowServer → Composer → reads SHM front slot → VRAM     │
 └───────────────────────────────────────────────────────────────┘
```

## Documents in this folder

| File | Contents |
|---|---|
| [architecture.md](architecture.md) | Client/server model, object lifecycle, SHM canvas, double-buffer swap, server and client class maps |
| [compositor.md](compositor.md) | Render pipeline — 3 phases (buildFrame, render, present), frame types, decoration rendering, damage system, 60 Hz loop |
| [window-manager.md](window-manager.md) | Z-order, focus, hit-testing, decoration hit zones, mouse routing, overlay system, Desktop and MainToolBar |
| [themes.md](themes.md) | Decoration theme system — `IDecorationTheme`, `IDecorationMetrics`, `ClassicDecorationTheme`, title bar layout, button bitmaps, icon cache |
| [resize.md](resize.md) | Edge detection (3×3 zone grid), drag accumulation, resize ACK handshake, maximize/restore |
| [timers-clipboard.md](timers-clipboard.md) | Timer system (16ms tick, one-shot/periodic, `TimerServer`) and clipboard (SHM-based, claim/request/data/lost) |
| [client-runtime.md](client-runtime.md) | `IClientRuntime`, `PosixClientRuntime`, `ClientDispatcher`, wake callback, background-to-UI-thread task dispatch |
| [transport.md](transport.md) | `IWindowTransport` / `IClientTransport` interfaces, `LocalSocketTransport` implementation, porting guide |
| [protocol.md](protocol.md) | `mkfree_msg` envelope, handshake, object commands, window opcodes, event table, payload structs |
