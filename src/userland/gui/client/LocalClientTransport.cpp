#include "LocalClientTransport.h"
#include <sys/socket.h>
#include <string.h>
#include <unistd.h>

LocalClientTransport::LocalClientTransport(const char* addr) : _fd(-1) {
    _fd = socket(AF_LOCAL, SOCK_STREAM, 0);
    if (_fd < 0) return;
    struct sockaddr sa;
    sa.sa_family = AF_LOCAL;
    strcpy(sa.sa_data, addr);
    ::connect(_fd, &sa, sizeof(sa));
}

LocalClientTransport::~LocalClientTransport() {
    close();
}

int LocalClientTransport::send(const void* buf, int size) {
    return ::send(_fd, buf, size, 0);
}

int LocalClientTransport::recv(void* buf, int size) {
    return ::recv(_fd, buf, size, 0);
}

int LocalClientTransport::available() const {
    return sock_available(_fd);
}

int LocalClientTransport::fd() const {
    return _fd;
}

void LocalClientTransport::close() {
    if (_fd >= 0) {
        ::close(_fd);
        _fd = -1;
    }
}
