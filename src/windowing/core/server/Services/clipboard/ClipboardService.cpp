#include "ClipboardService.h"
#include <IWindowTransport.h>
#include "../WindowServer.h"                //eCommandServer enum
#include "../ClientConnection.h"
#include "../../Objects/EventObject.h"
#include "../interface/ISharedMemory.h"
#include "../interface/ISharedMemoryService.h"
#include <mkfreewire.h>

ClipboardService::ClipboardService(IWindowTransport* transport,
                                   ClientConnection* clients,
                                   ISharedMemoryService* shmSvc)
    : _transport(transport), _clients(clients), _shmSvc(shmSvc),
      _ownerFd(-1), _ownerWid(-1),
      _mapping(0), _len(0) {}

ClipboardService::~ClipboardService() {
    releaseCurrent();
}

void ClipboardService::releaseCurrent() {
    if (_mapping) { _mapping->detach(); delete _mapping; _mapping = 0; }
    _len = 0;
}

void ClipboardService::claim(int fd, int wid, int shmkey, int len) {
    //Notificar al viejo owner si distinto — libera cache local.
    if (_ownerFd >= 0 && _ownerFd != fd) {
        Connection* conn = _clients->findByFd(_ownerFd);
        if (conn && conn->eventObj) conn->eventObj->post(EVENT_CLIPBOARD_LOST, 0, 0);
    }
    releaseCurrent();
    _ownerFd  = fd;
    _ownerWid = wid;
    if (shmkey > 0 && len > 0) {
        //attach mantiene refcount>=1 en el kernel — cuando el cliente owner
        //hace shmdt local, el segmento sigue vivo por esta ref. Cuando este
        //service haga detach/delete, el kernel borra si no queda nadie.
        _mapping = _shmSvc->attach(shmkey);
        _len = len;
    }
}

void ClipboardService::request(int fd, int /*wid_requester*/) {
    //Server ya tiene el shmkey del clipboard actual — enviamos directo al
    //requester via EventObject. Cliente hace shmat, lee, shmdt. Si no hay
    //clipboard, shmkey=0 y len=0 (retorna vacio en el cliente).
    int shmkey = (_mapping ? _mapping->key() : 0);
    Connection* conn = _clients->findByFd(fd);
    if (conn && conn->eventObj) {
        conn->eventObj->post(EVENT_CLIPBOARD_DATA, shmkey, _len);
    }
}

void ClipboardService::onClientDisconnect(int fd) {
    if (fd == _ownerFd) {
        releaseCurrent();
        _ownerFd  = -1;
        _ownerWid = -1;
    }
}
