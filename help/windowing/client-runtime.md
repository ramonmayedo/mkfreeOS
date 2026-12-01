# Client runtime — IClientRuntime and task dispatch

**Files:** `src/windowing/core/client/interface/IClientRuntime.h`, `src/userland/gui/client/GClient/PosixClientRuntime.h`, `src/windowing/core/client/ClientObjects/ClientDispatcher.h/.cpp`

---

## Overview

`IClientRuntime` is the client-side counterpart to the server's `ISynchronization`. It provides thread spawning, process/thread identification, and a task queue for shipping work from background threads onto the UI (main) thread safely.

```
Worker thread / timer thread
  → runtime->post(fn, arg)      enqueue task + fire wake callback
       │
       ▼
ClientDispatcher (thread-safe FIFO)
       │
       ▼
Main event loop — runtime->drainTasks()
  executes all pending tasks on the calling (main) thread
```

---

## IClientRuntime interface

**File:** `src/windowing/core/client/interface/IClientRuntime.h`

```cpp
class IClientRuntime {
public:
    // Thread control
    virtual void    spawnDetached(void* (*fn)(void*), void* arg) = 0;

    // Identity
    virtual int32_t pid() const = 0;
    virtual int32_t tid() const = 0;    // TID of the calling thread

    // Task queue — UI-thread protocol
    virtual void    post(void (*fn)(void*), void* arg) = 0;
    virtual int     drainTasks() = 0;   // execute all pending; return count

    // Wake callback: fired by post() to unblock main from recvServerMsg
    typedef void (*WakeFn)(void* ctx);
    virtual void    setWakeCallback(WakeFn fn, void* ctx) = 0;
};
```

---

## PosixClientRuntime

**File:** `src/userland/gui/client/GClient/PosixClientRuntime.h`

```cpp
class PosixClientRuntime : public IClientRuntime {
public:
    void spawnDetached(void* (*fn)(void*), void* arg) override {
        pthread_t t;
        pthread_create(&t, 0, fn, arg);
        pthread_detach(t);
    }

    int32_t pid() const override { return (int32_t) getpid(); }
    int32_t tid() const override { return (int32_t) pthread_self(); }

    void post(void (*fn)(void*), void* arg) override {
        _dispatcher.post(fn, arg);
        if (_wakeFn) _wakeFn(_wakeCtx);     // wake main thread
    }

    int drainTasks() override { return _dispatcher.drain(); }

    void setWakeCallback(WakeFn fn, void* ctx) override {
        _wakeFn  = fn;
        _wakeCtx = ctx;
    }

private:
    ClientDispatcher _dispatcher;
    WakeFn  _wakeFn  = 0;
    void*   _wakeCtx = 0;
};
```

---

## ClientDispatcher — thread-safe task queue

**File:** `src/windowing/core/client/ClientObjects/ClientDispatcher.h/.cpp`

Uses a swap-and-run drain pattern: the entire pending list is moved out under a mutex, then executed without holding the lock. This allows tasks to call `post()` re-entrantly.

```cpp
class ClientDispatcher {
public:
    typedef void (*TaskFn)(void*);

    void post(TaskFn fn, void* arg);
    int  drain();
    bool hasPending() const { return _count > 0; }  // lock-free hint

private:
    struct Task { TaskFn fn; void* arg; Task* next; };

    Task*            _head   = 0;
    Task*            _tail   = 0;
    volatile int     _count  = 0;
    pthread_mutex_t  _mutex;
};

void ClientDispatcher::post(TaskFn fn, void* arg) {
    Task* t = new Task{ fn, arg, 0 };
    pthread_mutex_lock(&_mutex);
    if (_tail) _tail->next = t; else _head = t;
    _tail = t;
    _count++;
    pthread_mutex_unlock(&_mutex);
}

int ClientDispatcher::drain() {
    // Swap entire list out under lock
    pthread_mutex_lock(&_mutex);
    Task* head = _head;
    _head = _tail = 0;
    int n = _count;
    _count = 0;
    pthread_mutex_unlock(&_mutex);

    // Execute without lock — allows re-entrancy
    int i = 0;
    while (head) {
        Task* next = head->next;
        head->fn(head->arg);
        delete head;
        head = next;
        i++;
    }
    return i;
}
```

---

## Wake callback — why it matters

The main thread normally blocks inside `recvServerMsg` waiting for the next server event. Without the wake mechanism, a background thread posting a task would have to wait up to the full `recvServerMsg` timeout before the task executes:

```
Without wake:
  Timer tick → post(fn) → main still blocked in recv(50ms timeout)
  → task runs up to 50ms late

With wake:
  Timer tick → post(fn) → wakeFn fires → CClient sends csWake to itself
                        → server echoes csWake → recvServerMsg returns
                        → drainTasks() runs fn immediately
```

`CClient` registers its own `wakeFn` at construction:

```cpp
runtime->setWakeCallback([](void* ctx) {
    ((CClient*) ctx)->sendWake();   // → csWake message on the socket
}, this);
```

The server's `csWake` handler simply echoes `EVENT_WAKE` back to the same client, unblocking the recv call.

---

## Typical client event loop

```cpp
GClient client;
auto wh = client.createWindow({100, 100, 800, 600});
client.show(wh.wid);

int cmd, p1, p2;
while (true) {
    // Block until a server event OR a wake from background work
    bool ok = client.recvServerMsg(&cmd, &p1, &p2);

    // Always drain pending tasks after returning from recv
    client.runtime()->drainTasks();

    if (!ok) break;

    switch (cmd) {
    case EVENT_WINDOW_CLOSED:  return 0;
    case EVENT_KEY_DOWN:       handleKey(p1, p2); break;
    case EVENT_RESIZE_REQUEST: handleResize(client, wh.wid); break;
    case EVENT_TIMER:          handleTimer(p1); break;
    case EVENT_WAKE:           break;  // just woke to drain tasks
    }
}
```

Background threads (timers, file I/O, network) post work via `runtime->post(fn, arg)`. All UI mutations run on the main thread inside `drainTasks()`.
