#ifndef SYS_SOCKET_H
#define SYS_SOCKET_H
#include <stddef.h>
#include <sys/types.h>

//Subset POSIX <sys/socket.h> — AF_LOCAL / SOCK_STREAM sobre el subsistema
//socket del kernel (SocketManager). send/recv son wrappers sobre write/read
//del fd — el mismo fd que devuelve socket() funciona con read()/write()/close().

#define AF_LOCAL     1
#define AF_UNIX      AF_LOCAL
#define SOCK_STREAM  1

//Direcciones para shutdown() — half-close POSIX.
#define SHUT_RD    0
#define SHUT_WR    1
#define SHUT_RDWR  2

typedef unsigned int socklen_t;

//sockaddr generico + sockaddr_un para AF_LOCAL. sun_path es el nombre del
//buzon publico (ej: "/svc/windowserver"), null-terminado, max 107 chars.
struct sockaddr {
    unsigned short sa_family;
    char           sa_data[108];
};

struct sockaddr_un {
    unsigned short sun_family;
    char           sun_path[108];
};

int socket    (int domain, int type, int protocol);
int bind      (int fd, const struct sockaddr* addr, socklen_t addrlen);
int listen    (int fd, int backlog);
int accept    (int fd, struct sockaddr* addr, socklen_t* addrlen);
int connect   (int fd, const struct sockaddr* addr, socklen_t addrlen);
int shutdown  (int fd, int how);
int socketpair(int domain, int type, int protocol, int sv[2]);

//Wrappers sobre write/read del fd. `flags` se ignora (no soportamos MSG_*).
ssize_t send(int fd, const void* buf, size_t len, int flags);
ssize_t recv(int fd,       void* buf, size_t len, int flags);

//Extension mkfreeOS: bytes readable sin bloquear (semantica de peek pero
//sin copiar datos). Retorna 0 si nada pendiente o socket no conectado.
//Nunca bloquea. Uso: event loops que quieren coalesce N eventos en 1 frame.
int sock_available(int fd);

//close(fd) vive en <unistd.h> y funciona sobre sockets sin cambios.

#endif
