#include "socket.h"
#include "../abi/SocketAbi.h"
#include "../../score.h"
#include "../../process/Process.h"
#include "../../object/IProcessHandleTable.h"
#include "../../object/handleids.h"
#include "../../socket/Socket.h"
#include "../../socket/SocketManager.h"
#include "../../socket/SocketHandleObject.h"
#include "../../socket/ISocketBuffer.h"

extern KernelCore core;

//Resuelve fd -> Socket* via el handle. Retorna 0 si el fd no existe o no es
//un socket. Todos los subcomandos (bind/listen/accept/connect) pasan por aqui.
static Socket* getSocket(Process* p, u32 fd) {
    IProcessHandleObject* h = p->handles->get(fd);
    if (!h) return 0;
    SocketHandleObject* so = (SocketHandleObject*) h->queryInterface(IID_HANDLE_SOCKET);
    if (!so) return 0;
    return so->getSocket();
}

u32 handleSocket(SyscallContext *ctx, u32 p1, u32 p2, u32 p3, u32 p4, u32 p5) {
    Process* process = ctx->process;
    switch ((int) p1) {
        case cmSocketCreate: {
            //p2=domain, p3=type, p4=proto. Solo AF_LOCAL/SOCK_STREAM soportado.
            if ((int) p2 != KAF_LOCAL || (int) p3 != KSOCK_STREAM) return (u32) -1;
            Socket* s = core.socketManager.create((eSocketDomain) p2, (eSocketType) p3);
            if (!s) return (u32) -1;
            SocketHandleObject* h = new SocketHandleObject(s, &core.socketManager);
            return (u32) process->handles->add(h);
        }
        case cmSocketBind: {
            //p2=fd, p3=(const char*)name
            Socket* s = getSocket(process, p2);
            if (!s) return (u32) -1;
            return (u32) core.socketManager.bind(s, (const char*) p3);
        }
        case cmSocketListen: {
            //p2=fd, p3=backlog
            Socket* s = getSocket(process, p2);
            if (!s) return (u32) -1;
            return (u32) core.socketManager.listen(s, (int) p3);
        }
        case cmSocketAccept: {
            //p2=fd. Bloquea hasta que llega un connect. Devuelve nuevo fd.
            Socket* listener = getSocket(process, p2);
            if (!listener) return (u32) -1;
            Socket* accepted = core.socketManager.accept(listener);
            if (!accepted) return (u32) -1;
            SocketHandleObject* h = new SocketHandleObject(accepted, &core.socketManager);
            return (u32) process->handles->add(h);
        }
        case cmSocketConnect: {
            //p2=fd, p3=(const char*)name
            Socket* client = getSocket(process, p2);
            if (!client) return (u32) -1;
            return (u32) core.socketManager.connect(client, (const char*) p3);
        }
        case cmSocketShutdown: {
            //p2=fd, p3=how (SOCKET_SHUT_RD/WR/RDWR)
            Socket* s = getSocket(process, p2);
            if (!s) return (u32) -1;
            core.socketManager.shutdown(s, (int) p3);
            return 0;
        }
        case cmSocketAvailable: {
            //p2=fd. Retorna bytes readable sin bloquear. Semantica non-blocking
            //peek: 0 = nada pendiente o socket no conectado / sin inbox. Nunca
            //bloquea. Uso tipico: event loops (libgui) para drenar cola antes
            //de gastar CPU en un repaint.
            Socket* s = getSocket(process, p2);
            if (!s || !s->inbox) return 0;
            return (u32) s->inbox->available();
        }
        case cmSocketSocketpair: {
            //p2 = int sv[2] en userspace.
            int* sv = (int*) p2;
            if (!sv) return (u32) -1;
            Socket* a = core.socketManager.create(SOCK_AF_LOCAL, SOCK_TYPE_STREAM);
            Socket* b = core.socketManager.create(SOCK_AF_LOCAL, SOCK_TYPE_STREAM);
            if (!a || !b) return (u32) -1;
            core.socketManager.pair(a, b);
            SocketHandleObject* hA = new SocketHandleObject(a, &core.socketManager);
            SocketHandleObject* hB = new SocketHandleObject(b, &core.socketManager);
            sv[0] = process->handles->add(hA);
            sv[1] = process->handles->add(hB);
            return 0;
        }
        default: return (u32) -1;
    }
}
