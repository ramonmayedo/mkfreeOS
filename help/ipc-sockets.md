# IPC and Sockets

mkfreeOS provides two inter-process communication mechanisms: a kernel-wide message queue (IPC) and AF_LOCAL stream sockets.

---

## IPC — Message Queue

**Files:** `src/kernel/core/ipc/`

### IPCMessage

```cpp
struct IPCMessage {
    u32 type;
    u32 senderPid;
    u32 data0;
    u32 data1;
};
```

### MessageQueueIpc

**File:** `src/kernel/core/ipc/MessageQueueIpc.h`

Global kernel-wide queue indexed by receiver PID. No internal locking — the calling `IpcService` holds the lock.

```cpp
int  send(u32 receiverPid, IPCMessage msg);   // enqueue; returns slot or -1 if full
bool receive(u32 receiverPid, IPCMessage* out);
bool hasMessage(u32 receiverPid);
```

### IpcService

**File:** `src/kernel/core/ipc/IpcService.h`

Wraps `MessageQueueIpc` with blocking send/receive semantics.

```cpp
int  send(u32 receiverPid, IPCMessage msg);
bool receive(u32 receiverPid, IPCMessage* out);
int  sendAndWait(u32 receiverPid, IPCMessage msg, IPCMessage* reply);
```

`receive()` blocks the calling thread via `SyncService::wait(WAIT_IPC_MESSAGE)` if no message is available.

---

## Sockets — AF_LOCAL / SOCK_STREAM

**Files:** `src/kernel/core/socket/`

The only supported socket domain is `AF_LOCAL` (Unix domain sockets) with `SOCK_STREAM` semantics.

---

### Socket states

```
ST_OPEN → ST_BOUND → ST_LISTENING
                           ↓ (server)
         ST_CONNECTED ←── accept()
         (client)
```

### Socket struct (key fields)

**File:** `src/kernel/core/socket/Socket.h`

```cpp
eSocketDomain domain;                      // AF_LOCAL
eSocketType   type;                        // SOCK_STREAM
const char*   boundName;                   // name registered via bind()
ISocketBuffer* inbox;                      // receive ring buffer (4 KB)
Socket*        peer;                       // connected peer socket
IntrusiveList<Socket*> pendingAccepts;     // listener queue
u32 readClosed, writeClosed;              // half-close flags
```

### ISocketBuffer

4 KB kernel page acting as a byte-oriented ring buffer.

```cpp
u32  write(const u8* buf, u32 len);
u32  read(u8* buf, u32 len);
u32  available();    // bytes ready to read
u32  free();         // bytes available to write
bool empty();
```

No internal locking — `SocketManager` serializes all buffer access.

---

### SocketManager

**File:** `src/kernel/core/socket/SocketManager.h`

Global coordinator for all socket operations.

```cpp
Socket* create();
int     bind(Socket*, const char* name);
int     listen(Socket*, int backlog);
Socket* accept(Socket*);       // blocks until a client connects
int     connect(Socket*, const char* name);
int     send(Socket*, const u8* buf, u32 len);
int     recv(Socket*, u8* buf, u32 len);
void    shutdown(Socket*, int how);  // SHUT_RD / SHUT_WR / SHUT_RDWR
void    close(Socket*);
```

---

### Connection flow

**Server side:**
```
create() → Socket (ST_OPEN)
bind("server_name") → ST_BOUND, add to boundSockets
listen(5) → ST_LISTENING

accept()
  → SyncService::wait(WAIT_SOCKET_ACCEPT, listener)
  → (blocked until client connects)
  → pendingAccepts.pop()
  → return peer socket (ST_CONNECTED)
```

**Client side:**
```
create() → Socket (ST_OPEN)
connect("server_name")
  → find listener via boundSockets
  → create peer socket (server-side accepted socket)
  → pair(client, peer)      // cross-link: client->peer = peer; peer->peer = client
  → push peer to listener->pendingAccepts
  → SyncService::notify(WAIT_SOCKET_ACCEPT, listener)
  → return 0 (connected)
```

---

### Data exchange flow

```
send(sock, buf, len)
  → write buf to sock->peer->inbox     // write to peer's receive buffer
  → SyncService::notify(WAIT_SOCKET_RECV, peer)   // wake any blocked recv()

recv(sock, buf, len)
  → if sock->inbox->empty():
      SyncService::wait(WAIT_SOCKET_RECV, sock)   // block until data arrives
  → sock->inbox->read(buf, len)
```

---

### Half-close (shutdown)

```
shutdown(sock, SHUT_WR)
  → sock->writeClosed = 1
  → SyncService::notify(WAIT_SOCKET_RECV, peer)   // wake peer so it sees EOF

shutdown(sock, SHUT_RD)
  → sock->readClosed = 1
  → SyncService::notify(WAIT_SOCKET_SEND, sock)   // wake any blocked send()
```

A `recv()` on a socket whose write end is closed by the peer returns 0 (EOF).

---

## Relationship: Sockets vs IPC

| Feature | IPC (MessageQueue) | Sockets (AF_LOCAL) |
|---|---|---|
| Transport | Message-based (fixed 16-byte struct) | Byte stream |
| Addressing | Receiver PID | Bound name string |
| Blocking | Yes (SyncService) | Yes (SyncService) |
| Bidirectional | No (one-way) | Yes (full-duplex) |
| Primary use | Kernel-to-process signals | GUI window server, user IPC |
