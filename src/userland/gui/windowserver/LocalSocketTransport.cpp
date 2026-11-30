#include "LocalSocketTransport.h"
#include <sys/socket.h>
#include <unistd.h>
#include <string.h>

LocalSocketTransport::LocalSocketTransport() : _listenFd(-1) {}

LocalSocketTransport::~LocalSocketTransport() {
    if (_listenFd >= 0) ::close(_listenFd);
}

bool LocalSocketTransport::listenAt(const char* address) {
    if (!address) return false;
    if (_listenFd >= 0) return true;             //idempotente
    _listenFd = ::socket(AF_LOCAL, SOCK_STREAM, 0);
    if (_listenFd < 0) return false;
    //Convencion AF_LOCAL en mkfreeOS: sa_data contiene el path directamente.
    struct sockaddr addr;
    addr.sa_family = AF_LOCAL;
    strcpy(addr.sa_data, address);
    if (::bind(_listenFd, &addr, sizeof(addr)) < 0) return false;
    if (::listen(_listenFd, 16)                 < 0) return false;
    return true;
}

int LocalSocketTransport::acceptOne() {
    if (_listenFd < 0) return -1;
    return ::accept(_listenFd, 0, 0);
}

int LocalSocketTransport::send(int fd, const void* buf, int size) {
    return ::send(fd, buf, size, 0);
}

int LocalSocketTransport::recv(int fd, void* buf, int size) {
    return ::recv(fd, buf, size, 0);
}

void LocalSocketTransport::close(int fd) {
    if (fd >= 0) ::close(fd);
}
