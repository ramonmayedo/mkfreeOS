#ifndef SOCKET_ABI_H
#define SOCKET_ABI_H

//Subcomandos del handler sysSocket. Sincronizar con library/code/sys_socket.cc.
//Nota: send/recv NO son subcomandos aqui — se implementan via write/read del fd
//(sysFileSystem + cmfWrite/cmfRead), que delegan al SocketHandleObject::write/read.
//close(fd) tampoco — pasa por cmfClose que hace release() sobre el handle.
enum commandSocket {
    cmSocketCreate   = 1,   //(domain, type, proto)         -> fd
    cmSocketBind     = 2,   //(fd, name_ptr)                -> 0 / -1
    cmSocketListen   = 3,   //(fd, backlog)                 -> 0 / -1
    cmSocketAccept   = 4,   //(fd)                          -> new_fd / -1 (bloquea)
    cmSocketConnect    = 5,   //(fd, name_ptr)                -> 0 / -1
    cmSocketShutdown   = 6,   //(fd, how)                     -> 0 / -1
    cmSocketSocketpair = 7,   //(sv_ptr int[2])               -> 0 / -1 (fds en sv[0], sv[1])
    cmSocketAvailable  = 8,   //(fd)                          -> bytes readable sin bloquear (0 si nada / no conectado)
};

//Familias y tipos (subset). Coinciden con library/includes/sys/socket.h.
#define KAF_LOCAL     1
#define KSOCK_STREAM  1

//Direcciones para shutdown() — coinciden con SHUT_RD/WR/RDWR de POSIX.
enum eSocketShutdown {
    SOCKET_SHUT_RD   = 0,
    SOCKET_SHUT_WR   = 1,
    SOCKET_SHUT_RDWR = 2
};

#endif
