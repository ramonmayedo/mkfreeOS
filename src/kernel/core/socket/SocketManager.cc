#include "SocketManager.h"
#include "ISocketBuffer.h"
#include "SocketRingBuffer.h"      //punto unico donde se elige la impl concreta
#include "../memory/KernelMemoryManager.h"
#include "../memory/KernelPagePool.h"
#include "../process/Thread.h"
#include "../process/IWaitManager.h"
#include "../process/ProcessManager.h"
#include "../scheduler/SchedulerService.h"
#include "../sync/SyncService.h"
#include "../sync/LockGuard.h"
#include "../syscall/abi/SocketAbi.h"      //eSocketShutdown

//Budget de paginas para inboxes de sockets conectados — 1 pagina de 4 KB por
//inbox. 64 => hasta 64 sockets CONNECTED concurrentes.
#define SOCKET_BUFFER_POOL_PAGES 64

void SocketManager::initialize(ProcessManager* pm, SyncService* async,
                               SchedulerService* aschedSvc) {
    processes = pm;
    sync      = async;
    schedSvc  = aschedSvc;
    pool      = kernelMemory->createPool(SOCKET_BUFFER_POOL_PAGES);
    //allSockets/boundSockets: LockedList se auto-inicializa via ctor default
    //(no requiere .initialize() explícito como el List<T> viejo).
}

Socket* SocketManager::create(eSocketDomain d, eSocketType t) {
    Socket* s = new Socket(this, d, t);
    allSockets.add(s);
    return s;
}

int SocketManager::bind(Socket* s, const char* name) {
    if (!s || !name)                        return -1;
    //Fix SMP (Fase 4b): estado bajo s->_lock. bind sobre socket nuevo suele
    //no tener contencion, pero bindeamos por consistencia.
    {
        LockGuard<SpinlockIrq> g(&s->_lock);
        if (s->state != ST_UNBOUND) return -1;
    }
    if (findByName(name) != 0)              return -1;
    //Copia inline en addressName (hasta 107 chars + NUL).
    int i = 0;
    while (name[i] && i < 107) { s->addressName[i] = name[i]; i++; }
    s->addressName[i] = 0;
    {
        LockGuard<SpinlockIrq> g(&s->_lock);
        s->state = ST_BOUND;
    }
    boundSockets.add(s);
    return 0;
}

int SocketManager::listen(Socket* s, int /*backlog*/) {
    if (!s) return -1;
    LockGuard<SpinlockIrq> g(&s->_lock);
    if (s->state != ST_BOUND) return -1;
    s->state = ST_LISTENING;
    return 0;
}

int SocketManager::connect(Socket* client, const char* name) {
    if (!client) return -1;
    {
        LockGuard<SpinlockIrq> g(&client->_lock);
        if (client->state != ST_UNBOUND) return -1;
    }
    Socket* server = findByName(name);
    if (!server) return -1;
    {
        LockGuard<SpinlockIrq> g(&server->_lock);
        if (server->state != ST_LISTENING) return -1;
    }

    //Creamos el peer server-side (accepted socket) que sera devuelto por accept.
    //`accepted` es nuevo — nadie lo tiene todavia, no requiere lock aca.
    Socket* accepted = new Socket(this, client->domain, client->type);
    allSockets.add(accepted);

    accepted->inbox = createBuffer();
    ISocketBuffer* clientInbox = createBuffer();

    //Fix SMP (Fase 4b): la asignacion cross de peer/state es bajo locks.
    //accepted es privado (no compartido aun), pero client puede estar siendo
    //observado por otro CPU (aunque usualmente el thread llamando connect
    //es su dueno unico). Locks por precaucion.
    {
        LockGuard<SpinlockIrq> g(&accepted->_lock);
        accepted->peer  = client;
        accepted->state = ST_CONNECTED;
    }
    {
        LockGuard<SpinlockIrq> g(&client->_lock);
        client->inbox = clientInbox;
        client->peer  = accepted;
        client->state = ST_CONNECTED;
    }

    //Encolar en el listener para que accept() lo recoja + despertar.
    server->pendingConnects.add(accepted);
    sync->notify(WAIT_SOCKET_ACCEPT, (u32) server);
    return 0;
}

void SocketManager::pair(Socket* a, Socket* b) {
    if (!a || !b) return;
    //Ambos quedan CONNECTED con inbox propio, cross-linkeados como peers.
    //Sockets nuevos — sin contencion.
    a->inbox = createBuffer();
    b->inbox = createBuffer();
    {
        LockGuard<SpinlockIrq> g(&a->_lock);
        a->peer  = b;
        a->state = ST_CONNECTED;
    }
    {
        LockGuard<SpinlockIrq> g(&b->_lock);
        b->peer  = a;
        b->state = ST_CONNECTED;
    }
}

//Fix SMP lost-wakeup: usa waitUntil (CV-style) en vez de check-then-wait.
//El patron viejo `while (isEmty()) wait();` tenia una ventana entre el check
//y el wait donde un connect en otro CPU podia enqueue + notify sin waiter
//registrado. En 1 CPU no reproduce (scheduler no preempta); en 2 CPU si.
static bool _acceptPredicate(void* ud) {
    Socket* listener = (Socket*) ud;
    return !listener->pendingConnects.isEmty();
}
Socket* SocketManager::accept(Socket* listener) {
    if (!listener) return 0;
    {
        LockGuard<SpinlockIrq> g(&listener->_lock);
        if (listener->state != ST_LISTENING) return 0;
    }
    sync->waitUntil(WAIT_SOCKET_ACCEPT, (u32) listener,
                    _acceptPredicate, listener);
    return listener->pendingConnects.removeFirst();
}

//Fix SMP (Fase 4b): snapshot + retain de peer bajo s->_lock. Retener a peer
//nos garantiza que no se destruira mientras usamos su inbox. peer flags
//(readClosed, state) se leen sin lock — reads volatiles de u8/int son
//atomicos en x86 alineado. Peor caso: leemos stale y un write extra fallara.
//Fix SMP lost-wakeup para send: predicate se cumple cuando hay espacio en el
//ring del peer O cuando el peer/nosotros cerramos (para retornar temprano).
struct _SendWaitCtx { Socket* s; Socket* peer; };
static bool _sendPredicate(void* ud) {
    _SendWaitCtx* c = (_SendWaitCtx*) ud;
    if (c->peer->inbox->free() > 0)                       return true;
    if (c->peer->readClosed || c->peer->state == ST_CLOSED) return true;
    //s puede haber cerrado write o cambiado de peer — chequeo minimo sin lock,
    //re-verificacion completa en el outer loop tras despertar.
    if (c->s->writeClosed)                                return true;
    return false;
}
int SocketManager::send(Socket* s, const void* buf, u32 len) {
    if (!s) return -1;

    Socket* peer = 0;
    {
        LockGuard<SpinlockIrq> g(&s->_lock);
        if (s->writeClosed)           return -1;
        if (s->state != ST_CONNECTED) return 0;
        peer = s->peer;
        if (!peer) return 0;
        peer->retain();   //atomic — peer no morira hasta nuestro release
    }
    if (!peer->inbox) { peer->release(); return 0; }
    if (peer->readClosed) { peer->release(); return -1; }

    const u8* src = (const u8*) buf;
    u32 total = 0;
    while (total < len) {
        //Re-check estado de s bajo s->_lock: peer pudo cambiar o s cerrar
        //write mientras estabamos bloqueados en wait.
        {
            LockGuard<SpinlockIrq> g(&s->_lock);
            if (s->writeClosed || s->peer != peer) {
                peer->release();
                return (total > 0) ? (int) total : -1;
            }
        }
        //Read peer flags sin lock — peer sigue vivo (retenido). Stale reads OK.
        if (peer->readClosed || peer->state == ST_CLOSED) {
            peer->release();
            return (total > 0) ? (int) total : -1;
        }

        u32 written = peer->inbox->write(src + total, len - total);
        if (written > 0) {
            total += written;
            //Hay bytes nuevos — despertar recv bloqueado en el inbox del peer.
            sync->notify(WAIT_SOCKET_RECV, (u32) peer);
            continue;
        }
        //Ring lleno — waitUntil elimina la race lost-wakeup del check
        //`written == 0` con un recv concurrente que drena y notifica.
        _SendWaitCtx ctx = { s, peer };
        sync->waitUntil(WAIT_SOCKET_SEND, (u32) peer, _sendPredicate, &ctx);
    }
    peer->release();
    return (int) total;
}

//Fix SMP (Fase 4b): snapshot + retain de peer bajo s->_lock para leer
//peer->writeClosed sin UAF. inbox del propio s es SPSC — reads/writes con
//atomic head/tail internos, no requiere lock aca.
//Fix SMP lost-wakeup para recv: predicate wakes cuando hay data disponible
//O cuando cerraron (para retornar 0). El chequeo completo (readClosed, state,
//peerWriteClosed) se re-hace en el outer loop tras despertar.
static bool _recvPredicate(void* ud) {
    Socket* s = (Socket*) ud;
    if (!s->inbox->empty()) return true;
    if (s->readClosed)      return true;
    //state y peer flags — reads volatiles sin lock (mismo criterio que el codigo
    //original). Si se leen stale, el outer loop lo re-verifica bajo lock.
    if (s->state == ST_CLOSED) return true;
    Socket* peer = s->peer;
    if (peer && peer->writeClosed) return true;
    return false;
}
int SocketManager::recv(Socket* s, void* buf, u32 len) {
    if (!s || !s->inbox) return -1;
    while (true) {
        bool readClosed;
        int  state;
        Socket* peer = 0;
        {
            LockGuard<SpinlockIrq> g(&s->_lock);
            readClosed = s->readClosed;
            state      = s->state;
            peer       = s->peer;
            if (peer) peer->retain();
        }
        bool peerWriteClosed = false;
        if (peer) {
            peerWriteClosed = peer->writeClosed;
            peer->release();
        }

        if (readClosed)                    return 0;    //EOF inmediato
        if (!s->inbox->empty())            break;        //drenar antes de EOF
        if (state == ST_CLOSED)            return 0;
        if (peer && peerWriteClosed)       return 0;    //peer cerro envio, nada mas
        //waitUntil elimina lost-wakeup: entre el check de inbox->empty() y el
        //wait, un send concurrente podia enqueue + notify sin waiter registrado.
        sync->waitUntil(WAIT_SOCKET_RECV, (u32) s, _recvPredicate, s);
    }
    u32 got = s->inbox->read(buf, len);
    //Espacio libre en nuestro inbox — despertar senders bloqueados que
    //estan escribiendo hacia `s` (destino).
    if (got > 0) sync->notify(WAIT_SOCKET_SEND, (u32) s);
    return (int) got;
}

//Fix SMP (Fase 4b): set flags bajo s->_lock. notify fuera del lock — no
//tomar spinlock durante wakeup.
void SocketManager::shutdown(Socket* s, int how) {
    if (!s) return;
    Socket* peer = 0;
    bool notifyPeerRecv = false;
    if (how == SOCKET_SHUT_RD || how == SOCKET_SHUT_RDWR) {
        {
            LockGuard<SpinlockIrq> g(&s->_lock);
            s->readClosed = true;
        }
        //Despertar recv bloqueado sobre este mismo socket — debe salir con 0.
        sync->notify(WAIT_SOCKET_RECV, (u32) s);
        //Senders escribiendo hacia `s` deben salir con error — su ring
        //destino ya no se drenara nunca.
        sync->notify(WAIT_SOCKET_SEND, (u32) s);
    }
    if (how == SOCKET_SHUT_WR || how == SOCKET_SHUT_RDWR) {
        {
            LockGuard<SpinlockIrq> g(&s->_lock);
            s->writeClosed = true;
            //Snapshot + retain peer para notify fuera del lock.
            peer = s->peer;
            if (peer) { peer->retain(); notifyPeerRecv = true; }
        }
        if (notifyPeerRecv) {
            sync->notify(WAIT_SOCKET_RECV, (u32) peer);
            peer->release();
        }
    }
}

//Invocado desde Socket::release() cuando refCount llega a 0. Hace SOLO el
//cleanup ordenado (notifica peer, retira de listas, cascade release en
//pendings). NO borra `s` — de eso se encarga Socket::release() con `delete
//this` tras nuestro retorno.
//
//Fix SMP (Fase 4b): snapshot + retain de peer bajo s->_lock; onPeerClosed
//sobre peer toma peer->_lock adentro. Sin ABBA (locks no nested).
void SocketManager::destroy(Socket* s) {
    if (!s) return;

    //Si estabamos conectados, notificar al peer para que su proximo recv
    //devuelva EOF. Snapshot + retain peer bajo s->_lock.
    Socket* peer = 0;
    {
        LockGuard<SpinlockIrq> g(&s->_lock);
        peer = s->peer;
        if (peer) peer->retain();
        s->peer = 0;
    }
    if (peer) {
        peer->onPeerClosed();   //toma peer->_lock adentro (sin nesting)
        sync->notify(WAIT_SOCKET_RECV, (u32) peer);
        //Senders escribiendo hacia `s` siguen dormidos en WAIT_SOCKET_SEND,
        //(u32) s. Despertarlos — al re-chequear estado saldran con error.
        sync->notify(WAIT_SOCKET_SEND, (u32) s);
        peer->release();
    }

    //Si eramos LISTENING con pendings, cada orphan pasa por su propio release.
    while (!s->pendingConnects.isEmty()) {
        Socket* orphan = s->pendingConnects.removeFirst();
        orphan->release();
    }

    //Retirar de las listas globales — importante hacerlo antes de que
    //Socket::release() ejecute `delete this`.
    boundSockets.remove(s);
    allSockets.remove(s);
}

Socket* SocketManager::findByName(const char* name) {
    //Walk atómico bajo lock manual — evita lock/unlock por cada getItem.
    boundSockets.lock();
    List<Socket*> &snap = boundSockets.unlocked();
    Socket* found = 0;
    int n = snap.count();
    for (int i = 0; i < n; i++) {
        Socket* s = snap.getItem(i);
        if (nameEquals(s->addressName, name)) { found = s; break; }
    }
    boundSockets.unlock();
    return found;
}

ISocketBuffer* SocketManager::createBuffer() {
    return new SocketRingBuffer(pool);
}

bool SocketManager::nameEquals(const char* a, const char* b) {
    for (int i = 0; i < 108; i++) {
        if (a[i] != b[i]) return false;
        if (a[i] == 0)    return true;
    }
    return true;
}
