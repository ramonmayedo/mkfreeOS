#include "../includes/sys/socket.h"
#include "../includes/syscall.h"
#include "../includes/unistd.h"        //read/write/close
#include "../includes/sys/types.h"

//SYNC WITH: kernel/core/syscall/abi/SocketAbi.h
enum commandSocket {
    cmSocketCreate     = 1,
    cmSocketBind       = 2,
    cmSocketListen     = 3,
    cmSocketAccept     = 4,
    cmSocketConnect    = 5,
    cmSocketShutdown   = 6,
    cmSocketSocketpair = 7,
    cmSocketAvailable  = 8
};

int socket(int domain, int type, int protocol) {
    return (int) sysCall_4(sysSocket, cmSocketCreate,
                           (u32) domain, (u32) type, (u32) protocol);
}

int bind(int fd, const struct sockaddr* addr, socklen_t /*addrlen*/) {
    if (!addr) return -1;
    //Convencion: para AF_LOCAL, sa_data es el sun_path directamente.
    return (int) sysCall_3(sysSocket, cmSocketBind,
                           (u32) fd, (uintptr_t) addr->sa_data);
}

int listen(int fd, int backlog) {
    return (int) sysCall_3(sysSocket, cmSocketListen,
                           (u32) fd, (u32) backlog);
}

int accept(int fd, struct sockaddr* /*addr*/, socklen_t* /*addrlen*/) {
    //Subset actual: no rellenamos addr/addrlen del cliente. Retorna new_fd.
    return (int) sysCall_2(sysSocket, cmSocketAccept, (u32) fd);
}

int connect(int fd, const struct sockaddr* addr, socklen_t /*addrlen*/) {
    if (!addr) return -1;
    return (int) sysCall_3(sysSocket, cmSocketConnect,
                           (u32) fd, (uintptr_t) addr->sa_data);
}

int shutdown(int fd, int how) {
    return (int) sysCall_3(sysSocket, cmSocketShutdown, (u32) fd, (u32) how);
}

int socketpair(int /*domain*/, int /*type*/, int /*protocol*/, int sv[2]) {
    //Kernel siempre crea AF_LOCAL/SOCK_STREAM (unico soportado hoy). Los args
    //de domain/type/protocol se ignoran por ahora — se documentan como POSIX.
    if (!sv) return -1;
    return (int) sysCall_2(sysSocket, cmSocketSocketpair, (uintptr_t) sv);
}

ssize_t send(int fd, const void* buf, size_t len, int /*flags*/) {
    return write(fd, (void*) buf, (int) len);
}

ssize_t recv(int fd, void* buf, size_t len, int /*flags*/) {
    return read(fd, buf, (int) len);
}

int sock_available(int fd) {
    //Non-blocking peek: bytes readable en el inbox del socket. Kernel
    //retorna 0 si fd invalido, socket no conectado o inbox vacio. Nunca
    //bloquea — safe para hot-loops de drain.
    return (int) sysCall_2(sysSocket, cmSocketAvailable, (u32) fd);
}
