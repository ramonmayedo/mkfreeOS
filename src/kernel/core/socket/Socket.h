#ifndef SOCKET_H
#define SOCKET_H
#include "../../defines/types.h"
#include "../../libs/collections/List.h"
#include "../../libs/collections/LockedList.h"
#include "../sync/Spinlock.h"

class ISocketBuffer;
class SocketManager;

enum eSocketState {
    ST_UNBOUND    = 0,
    ST_BOUND      = 1,
    ST_LISTENING  = 2,
    ST_CONNECTED  = 3,
    ST_CLOSED     = 4
};

enum eSocketDomain { SOCK_AF_LOCAL = 1 };
enum eSocketType   { SOCK_TYPE_STREAM = 1 };

//Endpoint kernel de un socket. Recurso compartido (NO implementa
//IProcessHandleObject — se envuelve en SocketHandleObject para el fd).
//
//Tres modos segun state:
//   ST_UNBOUND/BOUND     — socket recien creado, opcionalmente con nombre.
//   ST_LISTENING         — server: acepta clientes; pendingConnects es la
//                           cola de peers esperando accept().
//   ST_CONNECTED         — peer != 0, inbox activo. read desde inbox propio,
//                           write al peer->inbox.
//   ST_CLOSED            — peer se fue (o cerramos): reads devuelven EOF (0).
class Socket {
public:
    eSocketDomain      domain;
    eSocketType        type;
    eSocketState       state;
    char               addressName[108];    //POSIX sun_path
    Socket*            peer;                //endpoint remoto (CONNECTED)
    ISocketBuffer*     inbox;               //bytes entrantes (CONNECTED)
    //LISTENING: cola de peers esperando accept(). LockedList (SpinlockIrq
    //interno) — safe cuando el kernel se vuelva preemptible.
    LockedList<Socket*> pendingConnects;

    //Estado del endpoint local (POSIX shutdown). Cierran una direccion del
    //canal sin destruir el fd.
    bool               readClosed;          //recv devolvera 0 (EOF) inmediato
    bool               writeClosed;         //send devolvera -1 (EPIPE-like)

    Socket(SocketManager* mgr, eSocketDomain d, eSocketType t);
    ~Socket();

    //Fix SMP (Fase 4b): refCount atomico. retain/release usan
    //arch.atomic->fetchAdd/fetchSub — safe cross-CPU sin lock.
    void retain();
    void release();       //--refCount; si llega a 0, invoca manager->destroy(this)
    int  getRefCount() const { return (int) refCount; }

    //El peer se cerro — nulificamos y marcamos ST_CLOSED. NO llama release
    //sobre peer (evita cascada); el propio destructor del peer ya se ejecuto.
    //Toma _lock internamente.
    void onPeerClosed();

    //Fix SMP (Fase 4b): protege peer, state, readClosed, writeClosed contra
    //acceso concurrente (send/recv/shutdown/destroy en distintos CPUs).
    //Publico porque SocketManager accede a esos campos directamente y
    //necesita tomarlo. NO nestear con otro Socket::_lock (evitar ABBA) —
    //usar patron snapshot+retain para peer.
    SpinlockIrq    _lock;

private:
    SocketManager*  manager;
    volatile u32    refCount;   //atomic via arch.atomic
};

#endif
