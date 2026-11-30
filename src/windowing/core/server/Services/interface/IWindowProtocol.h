#ifndef IWINDOWPROTOCOL_H
#define IWINDOWPROTOCOL_H

class MainToolBar;

//Interfaz para el handler del wire protocol cliente<->server. Permite tener
//mas de una implementacion (mkfree_msg legacy, protocolo binario nuevo, etc.)
//sin tocar WindowServer ni la capa de aplicacion (WindowService).
//
//Contrato de threading: el caller (reader thread) toma el lock del server
//antes de llamar execute(). La impl NO debe re-lockear NI hacer send()
//directo — los sends se encolan en Connection::outgoing (via
//ClientConnection::queueTo(fd, ...)) y el caller los drena+flushea FUERA
//del lock (evita que un cliente slow bloquee al server entero).
class IWindowProtocol {
public:
    virtual ~IWindowProtocol() {}
    //`payload` es el buffer con los bytes extra que el reader thread ya
    //consumio del socket (Grect para OBJECT_WINDOW, WindowCommandHeader+data
    //para csCommandObject, array de Grect para csInvalidateRects, ...).
    //`payloadLen` puede ser 0 si el comando no lleva extra data.
    //La impl no debe llamar transport->recv — todo el input ya vino aca.
    virtual void execute(int clientFd, int command, int p1, int p2,
                         const char* payload, int payloadLen) = 0;
    //Toolbar se resuelve en onActivate(). Default no-op para impls que no lo
    //necesiten (protocolo mock, tests, etc.).
    virtual void setToolBar(MainToolBar* /*tb*/) {}
};

#endif
