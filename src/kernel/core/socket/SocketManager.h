#ifndef SOCKET_MANAGER_H
#define SOCKET_MANAGER_H
#include "../../defines/types.h"
#include "../../libs/collections/List.h"
#include "../../libs/collections/LockedList.h"
#include "Socket.h"

class KernelPagePool;
class ProcessManager;
class SyncService;
class SchedulerService;
class ISocketBuffer;

//Orquestador global del subsistema socket. Patron identico a IpcService:
//maneja la resolucion de nombre → Socket*, la cola de connects pendientes
//por listener, y el bloqueo/despertar via SyncService (WAIT_SOCKET_RECV,
//WAIT_SOCKET_ACCEPT).
class SocketManager {
public:
    //El KernelPagePool interno se crea via kernelMemory->createPool() en el
    //propio initialize — el caller no lo aporta.
    void initialize(ProcessManager* pm, SyncService* sync,
                    SchedulerService* schedSvc);

    Socket* create (eSocketDomain, eSocketType);
    int     bind   (Socket* s, const char* name);      //0 ok, -1 nombre en uso o socket ya bound
    int     listen (Socket* s, int backlog);           //marca ST_LISTENING (backlog informativo)
    int     connect(Socket* client, const char* name); //0 ok (cliente queda CONNECTED), -1 nombre no bound
    Socket* accept (Socket* listener);                 //bloquea hasta que haya pending; devuelve peer accepted (CONNECTED)
    void    pair   (Socket* a, Socket* b);             //cross-link + inbox: deja ambos ST_CONNECTED sin bind/listen/accept

    //Data plane — bytes por el inbox del peer / inbox propio.
    int     send   (Socket* s, const void* buf, u32 len);   //bytes escritos al peer->inbox; 0 si peer cerrado, -1 si (write|peer.read)Closed
    int     recv   (Socket* s, void* buf, u32 len);         //bytes leidos del s->inbox; bloquea si vacio; 0 si EOF (readClosed o peer.writeClosed sin datos)

    //Half-close POSIX. Marca readClosed/writeClosed segun `how`
    //(SOCKET_SHUT_RD/WR/RDWR) y despierta waiters afectados.
    void    shutdown(Socket* s, int how);

    //Cleanup — invocado por SocketHandleObject::~ al soltar el ultimo handle.
    void    destroy(Socket* s);

private:
    //Tablas globales del manager — LockedList (SpinlockIrq interno) para
    //safety cuando kernel sea preemptible. Bajo tráfico (create/destroy),
    //cost de lock/unlock despreciable.
    LockedList<Socket*> allSockets;      //track para debug/leak detection
    LockedList<Socket*> boundSockets;    //subset con nombre (findByName)
    ProcessManager*   processes;
    SyncService*      sync;
    SchedulerService* schedSvc;
    KernelPagePool*   pool;

    Socket*        findByName(const char* name);
    bool           nameEquals(const char* a, const char* b);
    //Punto unico de eleccion de la implementacion de buffer. Cambiar aqui
    //(y solo aqui) para sustituir SocketRingBuffer por otra ISocketBuffer.
    ISocketBuffer* createBuffer();
};

#endif
