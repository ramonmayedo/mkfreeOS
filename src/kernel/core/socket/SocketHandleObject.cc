#include "SocketHandleObject.h"
#include "Socket.h"
#include "SocketManager.h"
#include "../object/handleids.h"

SocketHandleObject::SocketHandleObject(Socket* s, SocketManager* m)
    : socket(s), mgr(m) {}

SocketHandleObject::~SocketHandleObject() {
    if (socket) socket->release();
    socket = 0;
}

int SocketHandleObject::read(void* buf, u32 size) {
    return mgr->recv(socket, buf, size);
}

int SocketHandleObject::write(void* buf, u32 size) {
    return mgr->send(socket, buf, size);
}

void* SocketHandleObject::queryInterface(u32 iid) {
    if (iid == IID_HANDLE_SOCKET) return this;
    return 0;
}
