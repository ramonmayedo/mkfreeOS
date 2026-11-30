#include "ClientConnection.h"
#include "../HandleTable/HandleTable.h"
#include "OutputQueue.h"
#include "WindowServer.h"
#include "interface/ISynchronization.h"

//Definido en WindowServer.cpp — writer thread por cliente. Drena la
//outputQueue de una Connection y hace transport->send(fd, ...).
extern "C" void* clientWriterThread(void*);

ClientConnection::ClientConnection(int apidServer, ISynchronization* sync) {
    pidServer = apidServer;
    _sync     = sync;
    cid       = 1;
}

int ClientConnection::addConnection(int fd) {
    Connection* c = new Connection;
    c->fd          = fd;
    c->cid         = cid++;
    c->handles     = new HandleTable();
    c->eventObj    = 0;   //se llena en onCreateConnection
    c->outputQueue = new OutputQueue(_sync);
    c->active      = true;
    connections.add(c);
    //Writer thread detached — sale solo cuando active=false. Es el ultimo
    //dueno de Connection (hace delete final tras salir del loop).
    _sync->spawnDetached(clientWriterThread, c);
    return c->cid;
}

void ClientConnection::removeConnection(int fd) {
    for (int i = 0; i < connections.count(); i++) {
        Connection* c = connections.getItem(i);
        if (c && c->fd == fd) {
            //closeAll libera las Window + timers del cliente antes de
            //senalar al writer.
            if (c->handles) {
                c->handles->closeAll();
                delete c->handles;
                c->handles = 0;
            }
            //Desenlaza de la lista PRIMERO — findByFd ya no la retorna.
            connections.delet(i);
            //Senala al writer que salga. El writer hace delete de outputQueue
            //+ delete de la propia Connection al terminar.
            c->active = false;
            c->outputQueue->shutdown();
            return;
        }
    }
}

Connection* ClientConnection::findByFd(int fd) const {
    for (int i = 0; i < connections.count(); i++) {
        Connection* c = connections.getItem(i);
        if (c && c->fd == fd) return c;
    }
    return 0;
}

ClientConnection::~ClientConnection() {
    while (connections.count()) {
        Connection* c = connections.removeFirst();
        if (c) {
            if (c->handles) {
                c->handles->closeAll();
                delete c->handles;
                c->handles = 0;
            }
            c->active = false;
            c->outputQueue->shutdown();
        }
    }
}
