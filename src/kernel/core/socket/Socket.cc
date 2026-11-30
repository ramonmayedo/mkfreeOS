#include "Socket.h"
#include "ISocketBuffer.h"
#include "SocketManager.h"
#include "../sync/LockGuard.h"
#include "../../architecture/arch.h"

extern Arch arch;

Socket::Socket(SocketManager* mgr, eSocketDomain d, eSocketType t)
    : domain(d), type(t), state(ST_UNBOUND), peer(0), inbox(0),
      readClosed(false), writeClosed(false),
      manager(mgr), refCount(1) {
    for (int i = 0; i < 108; i++) addressName[i] = 0;
}

Socket::~Socket() {
    delete inbox;
    //pendingConnects se limpia por el SocketManager antes de destruirnos.
}

//Fix SMP (Fase 4b): retain/release usan atomic ops. release detecta
//"last release" leyendo el valor ANTERIOR al decremento — chequear
//refCount==0 despues del decrement es racy (otro CPU podria hacer
//retain despues y volver a >0 antes de nuestro check).
void Socket::retain() {
    arch.atomic->fetchAdd(&refCount, 1);
}

void Socket::release() {
    u32 old = arch.atomic->fetchSub(&refCount, 1);
    if (old == 1) {
        //Fuimos el ultimo: cleanup + delete this. Nadie mas puede tocar
        //este Socket porque refCount==0 y refCount es la unica ref counted.
        if (manager) manager->destroy(this);
        delete this;
    }
}

void Socket::onPeerClosed() {
    LockGuard<SpinlockIrq> g(&_lock);
    peer  = 0;
    state = ST_CLOSED;
}
