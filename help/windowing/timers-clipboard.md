# Timers and clipboard

---

## Timer system

**Files:** `src/windowing/core/server/Services/events/TimerServer.h/.cpp`, `src/windowing/core/server/Objects/TimerObject.h`

### Architecture

`TimerServer` runs on a dedicated thread that ticks every 16 ms (the same cadence as the render loop). Each tick it increments an elapsed accumulator per active timer and fires `EVENT_TIMER` once the configured interval is reached.

```cpp
class TimerServer {
public:
    TimerServer(EventQueue* q, ISynchronization* sync);

    // Create a timer that fires to targetWindow every intervalMs
    int  createTimer(int targetWindow, int intervalMs, bool periodic);
    void destroyTimer(int id);

    static void* timerThreadEntry(void* arg);  // thread entry point

private:
    static const int MAX_TIMERS = 64;

    struct TimerEntry {
        int  id;
        int  targetWindow;
        int  intervalMs;
        int  elapsedMs;    // accumulator; reset on fire
        bool periodic;     // false = one-shot
        bool active;
    };

    void run();

    TimerEntry  _timers[MAX_TIMERS];
    int         _count;
    int         _nextId;
    EventQueue* _queue;   // NOT owned; shared with main event loop
    IMutex*     _mutex;
};
```

### Timer thread loop

```cpp
void TimerServer::run() {
    const int TICK_MS = 16;

    while (1) {
        msleep(TICK_MS);

        _mutex->lock();
        for (int i = 0; i < _count; i++) {
            if (!_timers[i].active) continue;

            _timers[i].elapsedMs += TICK_MS;
            if (_timers[i].elapsedMs >= _timers[i].intervalMs) {
                _timers[i].elapsedMs = 0;
                _queue->push(new TimerEvent(_timers[i].id,
                                            _timers[i].targetWindow));
                if (!_timers[i].periodic)
                    _timers[i].active = false;  // one-shot: deactivate
            }
        }
        _mutex->unlock();
    }
}
```

### Timer creation and destruction

```cpp
int TimerServer::createTimer(int targetWindow, int intervalMs, bool periodic) {
    _mutex->lock();
    // Find or extend a slot
    int slot = -1;
    for (int i = 0; i < _count; i++)
        if (!_timers[i].active) { slot = i; break; }
    if (slot < 0 && _count < MAX_TIMERS) slot = _count++;

    int id = 0;
    if (slot >= 0) {
        id = _nextId++;
        _timers[slot] = { id, targetWindow, intervalMs, 0, periodic, true };
    }
    _mutex->unlock();
    return id;
}

void TimerServer::destroyTimer(int id) {
    _mutex->lock();
    for (int i = 0; i < _count; i++)
        if (_timers[i].id == id) { _timers[i].active = false; break; }
    _mutex->unlock();
}
```

Slots are reused. `active = false` marks a slot free; the next `createTimer` call reuses it.

### TimerObject — per-client handle

`TimerObject` wraps a `TimerServer` timer ID inside the handle table. When the client calls `csDestroyObject`, the handle table calls `TimerObject::destroy()`, which deactivates the timer:

```cpp
class TimerObject : public IServerObject {
public:
    TimerObject(int tid, TimerServer* ts);
    const char* typeName() const override { return "timer"; }
protected:
    void destroy() override {
        if (_ts && _tid >= 0) { _ts->destroyTimer(_tid); _tid = -1; }
        delete this;
    }
private:
    int _tid;
    TimerServer* _ts;  // NOT owned
};
```

Timers are also automatically destroyed when the client disconnects, because `HandleTable::closeAll()` calls `destroy()` on every object in the table.

### Event flow

```
TimerServer thread               EventQueue            EventDispatcher (main thread)
  elapsedMs >= interval
  → push TimerEvent(id, wid)  ──────────────────►
                                                     popBlocking()
                                                     lock(g_stateMutex)
                                                     WindowServer::dispatch()
                                                       route() → findById(wid)
                                                       deliver() → EventObject::post
                                                                   EVENT_TIMER(id, 0)
                                                     unlock()
```

The client receives `EVENT_TIMER` on its event handle with `p1 = timerId`.

### Wire protocol

```cpp
// C→S: create timer
// csCreateObject(OBJECT_TIMER) + CreateTimerPayload
struct CreateTimerPayload {
    int wid;
    int intervalMs;
    int periodic;   // 0 = one-shot, 1 = repeating
};

// S→C: timer fired
// esEvent(eventHandle, EVENT_TIMER=0x10D, timerId, 0)
```

---

## Clipboard system

**Files:** `src/windowing/core/server/Services/clipboard/ClipboardService.h/.cpp`, `src/windowing/core/server/Objects/ClipboardObject.h`

### Architecture

The clipboard is a global singleton owned by one client at a time. Data is never copied through the server — it stays in the owner's SHM segment. The server attaches to that segment as a keep-alive reference, then hands the `shmkey` to requesters so they can attach directly.

```cpp
class ClipboardService {
public:
    ClipboardService(IWindowTransport* t, ClientConnection* clients,
                     ISharedMemoryService* shmSvc);

    void claim(int fd, int wid, int shmkey, int len);  // owner sets new data
    void request(int fd, int wid_requester);           // requester asks for data
    void onClientDisconnect(int fd);                   // cleanup on owner disconnect

private:
    void releaseCurrent();

    IWindowTransport*     _transport;  // NOT owned
    ClientConnection*     _clients;    // NOT owned
    ISharedMemoryService* _shmSvc;     // NOT owned

    int             _ownerFd;    // FD of current owner (-1 = none)
    int             _ownerWid;
    ISharedMemory*  _mapping;    // Server's SHM attach (keep-alive)
    int             _len;
};
```

### Claim flow

```
Client A
  1. shmget(IPC_PRIVATE, len, 0) → key
  2. shmat(key) → write data
  3. csCommandObject(clipboardHandle, CLIPBOARD_CLAIM, {wid, key, len})
```

```cpp
void ClipboardService::claim(int fd, int wid, int shmkey, int len) {
    // Notify previous owner of loss
    if (_ownerFd >= 0 && _ownerFd != fd) {
        Connection* conn = _clients->findByFd(_ownerFd);
        if (conn && conn->eventObj)
            conn->eventObj->post(EVENT_CLIPBOARD_LOST, 0, 0);
    }

    releaseCurrent();   // server shmdt of old segment

    _ownerFd  = fd;
    _ownerWid = wid;
    if (shmkey > 0 && len > 0) {
        _mapping = _shmSvc->attach(shmkey);  // server attaches → refcount ≥ 1
        _len = len;
    }
}

void ClipboardService::releaseCurrent() {
    if (_mapping) { _mapping->detach(); delete _mapping; _mapping = 0; }
    _len = 0;
}
```

The server's attachment prevents the kernel from destroying the segment when the owner calls `shmdt`. The segment lives until the server calls `shmdt` (via `releaseCurrent`).

### Request flow

```
Client B
  1. csCommandObject(clipboardHandle, CLIPBOARD_REQUEST, {wid_requester})
```

```cpp
void ClipboardService::request(int fd, int wid_requester) {
    int shmkey = (_mapping ? _mapping->key() : 0);
    int len    = (_mapping ? _len            : 0);
    Connection* conn = _clients->findByFd(fd);
    if (conn && conn->eventObj)
        conn->eventObj->post(EVENT_CLIPBOARD_DATA, shmkey, len);
}
```

```
Client B receives EVENT_CLIPBOARD_DATA(shmkey, len)
  2. shmat(shmkey) → read len bytes → shmdt
```

The data is never relayed through the server socket. Client B receives only the key and size; it performs its own `shmat/shmdt`.

### Disconnect cleanup

```cpp
void ClipboardService::onClientDisconnect(int fd) {
    if (fd == _ownerFd) {
        releaseCurrent();   // server shmdt → segment can now be destroyed
        _ownerFd  = -1;
        _ownerWid = -1;
    }
    // Requesters disconnecting need no action
}
```

`ClipboardObject::destroy()` calls this automatically; `HandleTable::closeAll()` triggers it on disconnect.

### Full data flow

```
Client A (owner)                 Server                  Client B (requester)
  shmget+shmat → write
  CLIPBOARD_CLAIM(key, len) ──►
                                 attach(key)              [waiting]
                                 store key+len
  [still alive]
                                                 CLIPBOARD_REQUEST ◄──
                                 EVENT_CLIPBOARD_DATA(key,len) ───────►
                                                          shmat(key)
                                                          read len bytes
                                                          shmdt
  [later: disconnect]
                                 releaseCurrent()
                                 (server shmdt)
                                 → segment freed by kernel
```

### Wire protocol

```cpp
// C→S commands (sent as csCommandObject on clipboard handle)
enum eClipboardOpcode {
    CLIPBOARD_CLAIM   = 1,  // payload: int wid, int shmkey, int len
    CLIPBOARD_REQUEST = 2,  // payload: int wid_requester
};

// S→C events
// esEvent(eventHandle, EVENT_CLIPBOARD_DATA=0x108, shmkey, len)
// esEvent(eventHandle, EVENT_CLIPBOARD_LOST=0x109, 0, 0)
```

`EVENT_CLIPBOARD_LOST` is sent to the previous owner when a new client claims the clipboard. The owner should stop using the segment and may `shmdt` it.
