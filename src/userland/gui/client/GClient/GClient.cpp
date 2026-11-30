#include "GClient.h"
#include "PosixClientRuntime.h"
#include "SystemVClientShmService.h"
#include <LocalClientTransport.h>
#include <unistd.h>

GClient::GClient(unsigned int handshakeFlags)
    : CClient(new LocalClientTransport("/svc/windowserver"),
              new SystemVClientShmService(),
              new PosixClientRuntime(),
              handshakeFlags) {
    //Apps windowed cierran stdin/stdout/stderr heredados del init.
    //Aqui en el composition root — no en CClient (que puede usarse sin GUI).
    close(0);
    close(1);
    close(2);
}

GClient::~GClient() {
    //GClient es el owner real de runtime() y shmService() — los crea en el ctor
    //y los borra aqui. CClient solo los referencia (no los destruye).
    //~GClient corre antes de ~CClient; en ese punto CClient sigue vivo y
    //sus getters son validos. ~CClient no usa estos punteros despues.
    delete runtime();
    delete shmService();
}
