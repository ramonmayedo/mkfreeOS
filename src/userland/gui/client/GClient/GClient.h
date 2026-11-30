#ifndef GCLIENT_H
#define GCLIENT_H
#include <CClient/CClient.h>

//Fachada de la GUI — composition root del cliente. Crea LocalClientTransport,
//PosixClientRuntime y SystemVClientShmService, y construye CClient sobre ellos.
//Las apps usan GClient en lugar de CClient directo.
//
//`handshakeFlags` — ver eHandshakeFlags en mkfreewire.h. Bitfield que dice
//al server que objetos pre-crear en el handshake (ej: HS_WANT_DEBUG_SUB).
//
//runtime() y shmService() se heredan de CClient — las apps los usan para
//inyectar dependencias en LocalTimerService.
class GClient : public CClient {
public:
    explicit GClient(unsigned int handshakeFlags = 0);
    ~GClient();  //borra runtime() y shmService() (GClient es el owner)
};

#endif
