#ifndef ICLIENTTRANSPORT_H
#define ICLIENTTRANSPORT_H

//Interfaz del transporte cliente→server. Solo el "tubo" (send/recv) sin
//semantica de protocolo — analogo a IWindowTransport en el server.
//LocalClientTransport implementa esta interfaz sobre AF_LOCAL socket.
class IClientTransport {
public:
    virtual ~IClientTransport() {}
    //Enviar bytes al server. Devuelve bytes enviados o < 0 en error.
    virtual int  send(const void* buf, int size) = 0;
    //Recibir bytes del server. Bloqueante. Devuelve bytes recibidos o <= 0.
    virtual int  recv(void* buf, int size) = 0;
    //Bytes disponibles sin bloquear (para hasPendingMsg).
    virtual int  available() const = 0;
    //fd bruto — lo necesita Clipboard para recv bloqueante propio.
    virtual int  fd() const = 0;
    //Cierra la conexion.
    virtual void close() = 0;
};

#endif
