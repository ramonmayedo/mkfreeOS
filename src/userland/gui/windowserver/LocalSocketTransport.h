#ifndef LOCALSOCKETTRANSPORT_H
#define LOCALSOCKETTRANSPORT_H
#include <IWindowTransport.h>

//Transporte AF_LOCAL socket — implementacion real usada por el
//windowserver. `listenAt` hace socket/bind/listen; `acceptOne` hace
//accept; send/recv/close mapean 1-a-1 a los syscalls POSIX con flags=0.
//
//El fd retornado por acceptOne es el fd POSIX real — otras impls (SHM,
//tests) usan handles sinteticos que interpretan a su manera.
class LocalSocketTransport : public IWindowTransport {
public:
    LocalSocketTransport();
    ~LocalSocketTransport() override;
    bool listenAt(const char* address) override;
    int  acceptOne()                   override;
    int  send(int fd, const void* buf, int size) override;
    int  recv(int fd,       void* buf, int size) override;
    void close(int fd)                 override;
private:
    int _listenFd;   //-1 hasta listenAt exitoso
};

#endif
