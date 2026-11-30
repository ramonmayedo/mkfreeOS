#include "ClipboardObject.h"
#include "../Services/clipboard/ClipboardService.h"
#include <mkfreewire.h>
#include <commands.h>     //eClipboardOpcode

ClipboardObject::ClipboardObject(int fd, ClipboardService* svc)
    : _fd(fd), _svc(svc) {}

int ClipboardObject::command(int opcode, const void* data, int size) {
    if (!_svc) return -1;
    switch (opcode) {
        case CLIPBOARD_CLAIM: {
            //Nuevo layout SHM: payload = { int wid, int shmkey, int len }.
            //Los bytes no viajan por el socket — el owner escribe en el SHM
            //y solo pasa la key. shmkey=0/len=0 = clipboard vacio.
            if (size < 3 * (int) sizeof(int)) return -1;
            const int* p = (const int*) data;
            _svc->claim(_fd, p[0], p[1], p[2]);
            return 0;
        }
        case CLIPBOARD_REQUEST: {
            if (size < (int) sizeof(int)) return -1;
            int wid_req = *(const int*) data;
            _svc->request(_fd, wid_req);
            return 0;
        }
    }
    return -1;
}

void ClipboardObject::destroy() {
    //Limpia owner/requester si el cliente los tenia. Reemplaza el
    //`clipboard()->onClientDisconnect(fd)` explicito del reader thread.
    if (_svc) _svc->onClientDisconnect(_fd);
    delete this;
}
