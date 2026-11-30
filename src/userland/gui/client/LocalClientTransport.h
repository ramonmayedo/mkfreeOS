#ifndef LOCALCLIENTTRANSPORT_H
#define LOCALCLIENTTRANSPORT_H
#include <IClientTransport.h>

//Transporte AF_LOCAL socket — implementacion concreta de IClientTransport.
//El constructor hace socket + connect al server. Analogo a LocalSocketTransport
//en el server (lado servidor).
class LocalClientTransport : public IClientTransport {
public:
    explicit LocalClientTransport(const char* serverAddr);
    ~LocalClientTransport() override;

    int  send(const void* buf, int size) override;
    int  recv(void* buf, int size) override;
    int  available() const override;
    int  fd() const override;
    void close() override;

private:
    int _fd;
};

#endif
