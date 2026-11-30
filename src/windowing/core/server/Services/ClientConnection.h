#ifndef CLIENTCONNECTION_H
#define CLIENTCONNECTION_H
#include <basics/list.h>

class HandleTable;
class EventObject;
class OutputQueue;
class ISynchronization;

//Registro de un cliente conectado. Cada Connection es dueña de una
//HandleTable local — los recursos que el cliente crea (ventanas, timers,
//etc.) se registran ahi y se liberan automaticamente al desconectar.
//
//Ademas cada Connection tiene su OutputQueue + writer thread dedicado:
//todos los sends server→cliente pasan por outputQueue->push, y el writer
//thread drena y hace transport->send. Serializa sends por cliente sin
//depender del g_stateMutex global.
struct Connection {
    int          fd;         //socket fd — identificador del cliente
    int          cid;        //id secuencial del server (informativo)
    HandleTable* handles;    //owned — creada en addConnection, borrada en removeConnection
    EventObject* eventObj;   //NOT owned — vive en HandleTable. F6-incremental:
                             //shortcut para deliver que hace post() de clicks.
                             //Se llena en onCreateConnection. Null hasta entonces.
    OutputQueue* outputQueue; //owned — writer thread hace el delete final
    volatile bool active;     //writer thread chequea; removeConnection lo pasa a false
};

class ClientConnection {
public:
    ClientConnection(int apidServer, ISynchronization* sync);
    ~ClientConnection();

    //Alta al conectar. Crea Connection + HandleTable + OutputQueue +
    //spawnea el writer thread. Retorna cid.
    int  addConnection(int fd);
    //Baja al desconectar. Cierra handles + marca inactive + desenlaza.
    //El writer thread es el ultimo dueno: al detectar `!active`, hace
    //delete de outputQueue + delete de la propia Connection.
    void removeConnection(int fd);
    //Lookup por fd. 0 si no existe.
    Connection* findByFd(int fd) const;

private:
    int               pidServer;
    ISynchronization* _sync;       //not owned
    Clist<Connection*> connections;
    int cid;
};

#endif
