#ifndef SOCKET_HANDLE_OBJECT_H
#define SOCKET_HANDLE_OBJECT_H
#include "../../contracts/object/IProcessHandleObject.h"

class Socket;
class SocketManager;

//Wrapper per-proceso sobre un Socket. Vive en HandleTable del proceso; el
//Socket subyacente es el recurso kernel compartido.
//
//Ownership / refcount:
//  - El ctor ADOPTA la referencia inicial del Socket (no llama retain).
//    SocketManager::create()/accept() devuelven Socket con refCount=1.
//  - El dtor solo hace socket->release(). Es Socket::release() quien detecta
//    el ultimo release e invoca manager->destroy() para cleanup + delete —
//    el wrapper NO conoce el mecanismo.
//  - Para crear un segundo wrapper sobre el mismo Socket (dup(fd) futuro),
//    el caller debe llamar socket->retain() ANTES de instanciar el nuevo
//    SocketHandleObject.
class SocketHandleObject : public IProcessHandleObject {
public:
    SocketHandleObject(Socket* s, SocketManager* m);
    ~SocketHandleObject() override;

    int  read (void* buf, u32 size) override;   //= mgr->recv(socket, buf, size)
    int  write(void* buf, u32 size) override;   //= mgr->send(socket, buf, size)
    void* queryInterface(u32 iid) override;
    const char* typeName() const override { return "socket"; }

    Socket* getSocket() { return socket; }

private:
    Socket*        socket;
    SocketManager* mgr;
};

#endif
