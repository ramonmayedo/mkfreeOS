#ifndef LEGACYWINDOWPROTOCOL_H
#define LEGACYWINDOWPROTOCOL_H
#include "../interface/IWindowProtocol.h"

class WindowService;
class IWindowTransport;

//Implementacion del wire protocol legacy (mkfree_msg + transport pluggable).
//Solo traduce bytes <-> llamadas al WindowService. Cero logica de negocio.
//El transport es inyectado — el protocol usa transport->recv() para drenar
//payloads y transport->send() para replies inmediatas al mismo cliente.
class LegacyWindowProtocol : public IWindowProtocol {
public:
    LegacyWindowProtocol(WindowService* svc, IWindowTransport* transport);
    void execute(int clientFd, int command, int p1, int p2,
                 const char* payload, int payloadLen) override;
    void setToolBar(MainToolBar* tb) override;   //delega en el service

private:
    //`payload` = HandshakeFlags (4 bytes) leidos por el reader del client fd.
    //Puede ser null si el cliente envio un handshake legacy sin payload.
    void onCreateConnection(int fd, const char* payload, int payloadLen);
    //Wire generico (F2): lifecycle de objetos. `payload` viene pre-leido
    //por el reader thread (Grect / CreateTimerPayload / CreateDebugBufferPayload
    //segun `type`); NO llamar transport->recv aca.
    void onCreateObject(int fd, int type, int payloadSize, const char* payload);
    void onDestroyObject(int fd, int handle);
    //Wire generico (F3): ioctl-style para configuracion. `payload` es
    //WindowCommandHeader + opcode-specific bytes.
    void onCommandObject(int fd, int handle, int payloadSize, const char* payload);
    //`payload` = 1 Grect ya leido por el reader.
    void onInvalidateRect(int fd, int p1, const char* payload);
    //`payload` = array de `count` Grect ya leido por el reader.
    void onInvalidateRects(int fd, int wid, int count, const char* payload);
    void onWake(int fd);

    WindowService*    _service;
    IWindowTransport* _transport;   //not owned; usado para recv/send
};

#endif
