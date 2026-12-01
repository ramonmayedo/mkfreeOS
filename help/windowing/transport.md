# Transport layer

The windowing subsystem treats the communication channel between client and server as an abstract byte stream. Neither the protocol layer nor the compositor knows whether that stream is an AF_LOCAL socket, a TCP connection, a named pipe, or anything else. Swapping the transport requires implementing two interfaces and changing one construction call — no protocol or rendering code changes.

---

## Server transport — `IWindowTransport`

**File:** `src/windowing/transport/IWindowTransport.h`

```cpp
class IWindowTransport {
public:
    virtual ~IWindowTransport() {}
    virtual bool listenAt(const char* address) = 0;  // bind + listen
    virtual int  acceptOne()                   = 0;  // block until client; return fd-like handle
    virtual int  send(int connHandle, const void* buf, int size) = 0;
    virtual int  recv(int connHandle,       void* buf, int size) = 0;
    virtual void close(int connHandle)         = 0;
};
```

The server calls `listenAt("/svc/windowserver")` once at startup, then loops on `acceptOne()`. Each accepted handle identifies one client for subsequent `send` / `recv` / `close` calls.

**AF_LOCAL implementation:** `src/userland/gui/windowserver/LocalSocketTransport.h`

```cpp
class LocalSocketTransport : public IWindowTransport {
public:
    LocalSocketTransport();
    ~LocalSocketTransport() override;

    bool listenAt(const char* address) override;  // bind + listen on AF_LOCAL path
    int  acceptOne()                   override;  // accept(); returns client socket fd
    int  send(int fd, const void* buf, int size) override;
    int  recv(int fd,       void* buf, int size) override;
    void close(int fd)                 override;
private:
    int _listenFd;   // -1 until listenAt() succeeds
};
```

---

## Client transport — `IClientTransport`

**File:** `src/windowing/transport/IClientTransport.h`

```cpp
class IClientTransport {
public:
    virtual ~IClientTransport() {}
    virtual int  send(const void* buf, int size) = 0;
    virtual int  recv(      void* buf, int size) = 0;
    virtual int  available() const               = 0;  // bytes ready without blocking
    virtual int  fd()        const               = 0;  // raw fd (used by clipboard path)
    virtual void close()                         = 0;
};
```

**AF_LOCAL implementation:** `src/userland/gui/client/LocalClientTransport.h`

Connects to `/svc/windowserver` on construction. `available()` returns the result of a non-blocking `recv` peek so the event loop can check for messages without blocking.

---

## Protocol handler — `IWindowProtocol`

**File:** `src/windowing/core/server/Services/interface/IWindowProtocol.h`

```cpp
class IWindowProtocol {
public:
    virtual ~IWindowProtocol() {}
    virtual void execute(int clientFd, int command, int p1, int p2,
                         const char* payload, int payloadLen) = 0;
};
```

The reader thread calls `execute()` for each message it decodes. The current implementation is `LegacyWindowProtocol` (`src/windowing/core/server/Services/windows/LegacyWindowProtocol.h`), which dispatches to `WindowService`. The protocol handler is injected into `WindowServer` at construction, so it can be replaced without touching the reader or transport layers.

---

## Shared-memory service — `IClientShmService`

**File:** `src/windowing/core/client/interface/IClientShmService.h`

```cpp
class IClientSharedMemory {
public:
    virtual void* data()   = 0;  // mapped address
    virtual int   key()    = 0;  // shmget key passed to server
    virtual void  detach() = 0;  // shmdt
};

class IClientShmService {
public:
    virtual IClientSharedMemory* create(int bytes) = 0;  // shmget + shmat
    virtual IClientSharedMemory* attach(int key)   = 0;  // shmat to existing segment
};
```

The server side mirrors this with `ISharedMemory` (`src/windowing/core/server/Services/interface/ISharedMemory.h`). Both are injected at construction, so a port to an OS without System V IPC only needs new implementations of these two interfaces.

---

## Synchronization — `ISynchronization`

**File:** `src/windowing/core/server/Services/interface/ISynchronization.h`

```cpp
class ISynchronization {
public:
    virtual IMutex*     createMutex()                                = 0;
    virtual ISemaphore* createSemaphore(int initial)                 = 0;
    virtual void        spawnDetached(void* (*fn)(void*), void* arg) = 0;
};

class IMutex     { virtual void lock();   virtual void unlock(); };
class ISemaphore { virtual void wait();   virtual void post();   };
```

The mkfreeOS implementation is `PosixSynchronization` (`src/userland/gui/windowserver/PosixSynchronization.h`), which wraps `pthread_mutex_t` and `sem_t`. `spawnDetached()` calls `pthread_create` + `pthread_detach`. This interface is injected into `ClientConnection` and `EventQueue`.

---

## Application launcher — `IApplicationLauncher`

**File:** `src/windowing/core/server/Services/interface/IApplicationLauncher.h`

```cpp
class IApplicationLauncher {
public:
    virtual void launch(const char* path, char** argv) = 0;
};
```

The mkfreeOS implementation is `PosixApplicationLauncher` (`src/userland/gui/windowserver/PosixApplicationLauncher.h`). It deep-copies `path` and `argv`, spawns a detached pthread, and calls `execv()` inside that thread. The window server uses this to start the first application after boot.

---

## Shared memory — server side — `ISharedMemoryService`

**File:** `src/windowing/core/server/Services/interface/ISharedMemory.h`

```cpp
class ISharedMemory {
public:
    virtual void* address() const = 0;
    virtual int   size()    const = 0;
    virtual int   key()     const = 0;  // the key sent to the client
    virtual void  detach()        = 0;  // shmdt — does NOT destroy the segment
};

class ISharedMemoryService {
public:
    virtual ISharedMemory* create(int sizeBytes) = 0;  // shmget + shmat
    virtual ISharedMemory* attach(int key)       = 0;  // shmat to existing
    virtual void           destroy(int key)      = 0;  // shmctl IPC_RMID
};
```

The mkfreeOS implementation is `SystemVSharedMemory` / `SystemVSharedMemoryService` (`src/userland/gui/windowserver/SystemVSharedMemory.h`). `create()` calls `shmget(IPC_PRIVATE, size, 0)` then `shmat()`. `destroy()` calls `shmctl(IPC_RMID)`.

---

## Porting to another OS or transport

To run the window server and client library on a different OS, replace these components. All are injected at the composition root (`main()` of the server and `GClient` constructor on the client); nothing else needs to change.

| Component | Interface | mkfreeOS impl | What to replace |
|---|---|---|---|
| Server socket | `IWindowTransport` | `LocalSocketTransport` | Any byte-stream IPC (TCP, pipe, etc.) |
| Client socket | `IClientTransport` | `LocalClientTransport` | Matching client side |
| Server SHM | `ISharedMemoryService` | `SystemVSharedMemoryService` | OS shared-memory API |
| Client SHM | `IClientShmService` | `SystemVClientShmService` | OS shared-memory API |
| Sync primitives | `ISynchronization` | `PosixSynchronization` | OS threads + mutexes + semaphores |
| App launcher | `IApplicationLauncher` | `PosixApplicationLauncher` | OS process spawn (CreateProcess, etc.) |
| Framebuffer output | `IVideoOutput` | `PrimaryVideoOutput` | DRM/KMS, GDI, SDL, etc. |
| Input events | `EventServer` (no interface) | Opens `dev/input/*` fds | Replace class; push same `IEvent*` types |

**What never changes regardless of OS:**
- `mkfreewire.h` — protocol structs, enums, payload layouts
- `WindowServer`, `WindowService`, `Composer`, `WindowManager` — server logic
- `CClient`, `CWindow`, `WindowSurface` — client library
- `HandleTable`, `EventQueue`, `OutputQueue` — internal infrastructure
- The event loop, message dispatch, double-buffer swap protocol
