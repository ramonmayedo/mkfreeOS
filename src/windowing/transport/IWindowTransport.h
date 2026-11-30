#ifndef IWINDOWTRANSPORT_H
#define IWINDOWTRANSPORT_H

//Contrato del transporte del WindowServer. Abstrae listen/accept/send/recv
//del wire concreto (sockets AF_LOCAL hoy; SHM ring, virtio, pipe, network
//manana). El server + protocol + services dependen SOLO de esta interfaz
//— cambiar transporte = escribir otra impl sin tocar el resto.
//
//Modelo: el transporte expone conexiones identificadas por un handle
//opaco (int fd). Para sockets es el fd real; para SHM podria ser un
//slot index; para tests un id sintetico.
//
//Simetria con IDebugTransport (del bus de debug) — misma filosofia de
//separar CANAL de PROTOCOLO. Aca el "protocolo" es LegacyWindowProtocol.
class IWindowTransport {
public:
    virtual ~IWindowTransport() {}

    //Setup — vincula al endpoint (path/name segun la impl).
    //Retorna true si se pudo escuchar. Idempotente (segunda llamada = no-op).
    virtual bool listenAt(const char* address) = 0;

    //Bloquea hasta que llegue una conexion. Retorna handle opaco (>=0) o
    //-1 si error. Cada handle sobrevive hasta que se llame close(handle).
    virtual int  acceptOne() = 0;

    //I/O por conexion. Semantica POSIX: send/recv retornan bytes efectivos,
    //<=0 en error/EOF. Sin flags (el transporte los aplica si aplica).
    virtual int  send(int connFd, const void* buf, int size) = 0;
    virtual int  recv(int connFd,       void* buf, int size) = 0;

    //Libera el handle. Idempotente.
    virtual void close(int connFd) = 0;
};

#endif
