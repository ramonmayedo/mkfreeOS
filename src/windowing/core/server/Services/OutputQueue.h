#ifndef OUTPUTQUEUE_H
#define OUTPUTQUEUE_H
#include <basics/list.h>
#include "interface/ISynchronization.h"

//Mensaje saliente hacia un cliente. Copia los bytes en push (owned).
struct OutMessage {
    char* bytes;
    int   len;
    OutMessage(const void* src, int alen);
    ~OutMessage();
};

//Cola FIFO thread-safe de OutMessage* dirigidos a UN cliente. Productor(es):
//varios threads del server (dispatcher, reader, timer, etc.). Consumidor:
//el clientWriterThread dedicado al cliente, que drena y hace transport->send.
//
//push() copia los bytes. pop() entrega ownership (caller hace delete).
//pop() NO bloquea — retorna 0 si esta vacia.
//popBlocking() bloquea en semaforo hasta que haya un mensaje — sin polling.
//shutdown() despierta el writer para que pueda notar conn->active==false.
class OutputQueue {
public:
    explicit OutputQueue(ISynchronization* sync);
    ~OutputQueue();

    void        push(const void* bytes, int len);
    OutMessage* pop();
    OutMessage* popBlocking();
    void        shutdown();

private:
    Clist<OutMessage*> _queue;
    IMutex*            _mutex;   //owned
    ISemaphore*        _sem;     //owned
};

#endif
