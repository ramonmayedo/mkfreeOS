#ifndef CLIPBOARDSERVICE_H
#define CLIPBOARDSERVICE_H

class IWindowTransport;
class ISharedMemory;
class ISharedMemoryService;
class ClientConnection;

//Directorio de ownership del portapapeles global + owner del SHM que
//contiene los bytes. El cliente owner crea el SHM en setText y le pasa
//el shmkey al server via CLIPBOARD_CLAIM; el server hace shmat para
//mantener el segmento vivo aunque el owner muera, y lo entrega a
//requesters directamente (EVENT_CLIPBOARD_DATA(shmkey, len)). El wire NO
//transporta bytes — solo control.
//
//Sends directos al transport bajo el state lock — send() AF_LOCAL es
//no-bloqueante en mkfreeOS.
class ClipboardService {
public:
    ClipboardService(IWindowTransport* transport, ClientConnection* clients,
                     ISharedMemoryService* shmSvc);
    ~ClipboardService();

    //shmkey=0/len=0 = clipboard vacio (por ejemplo, un cliente reclama
    //ownership pero limpio texto). Server hace shmdt+release del SHM viejo.
    void claim(int fd, int wid, int shmkey, int len);
    //Envia EVENT_CLIPBOARD_DATA(shmkey, len) directo al requester — sin
    //handshake ProvideRequest hacia el owner. Si no hay clipboard,
    //envia EVENT_CLIPBOARD_DATA(0, 0).
    void request(int fd, int wid_requester);
    void onClientDisconnect(int fd);

private:
    void releaseCurrent();   //shmdt + release del SHM actual (si hay)

    IWindowTransport*     _transport;   //not owned
    ClientConnection*    _clients;     //not owned — para lookup del eventObj per-fd
    ISharedMemoryService* _shmSvc;     //not owned
    int                   _ownerFd;
    int                   _ownerWid;
    ISharedMemory*        _mapping;    //owned — attachment al SHM del cliente (keepalive)
    int                   _len;
};

#endif
