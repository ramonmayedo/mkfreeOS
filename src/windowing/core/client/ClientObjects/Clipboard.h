#ifndef CLIPBOARD_H
#define CLIPBOARD_H
#include <mkfreewire.h>

class CClient;
class IClientShmService;
class IClientSharedMemory;

//Cliente del portapapeles global. Encapsula:
//  - cache local de texto claimed (fast-path para propio getText — evita
//    shmat de si mismo).
//  - SHM propio con los bytes: setText crea shmget, escribe, pasa el
//    shmkey al server via CLIPBOARD_CLAIM. El server hace shmat y sirve
//    el shmkey a requesters (EVENT_CLIPBOARD_DATA(shmkey, len)). Los bytes
//    NUNCA viajan por el socket.
//  - queue anti-race para mensajes que llegan durante getText bloqueado.
//  - todo el wire del clipboard via csCommandObject(clipHandle, ...).
//
//Se instancia una vez por CClient. En su ctor, hace csCreateObject(
//OBJECT_CLIPBOARD) para obtener un handle en la HandleTable server-side.
class Clipboard {
public:
    Clipboard(CClient* client, IClientShmService* shmSvc);
    ~Clipboard();

    //Cache local + shmget/shmat/memcpy/shmdt + CLIPBOARD_CLAIM(wid,shmkey,len).
    void setText(int wid, const char* text, int len);

    //Si somos owner → retorna del cache local (shortcut evita deadlock por
    //auto-referencia). Sino → CLIPBOARD_REQUEST + bloquea hasta recibir
    //EVENT_CLIPBOARD_DATA(shmkey,len), mounts SHM, memcpy, shmdt.
    int  getText(int wid, char* outBuf, int maxLen);

    //Invocado al recibir EVENT_CLIPBOARD_LOST — libera cache local (bytes en
    //el SHM del owner nuevo, no aca).
    void onLost();

    //CClient::recvServerMsg drena esta cola antes del socket para
    //devolver mensajes bufferedos durante getText(). false si vacia.
    bool tryPopPending(mkfree_msg* out);

    //Sin consumir: hay mensajes en la cola anti-race.
    bool hasPending() const { return !pendingEmpty(); }

private:
    CClient*            _client;   //NOT owned — nos posee
    IClientShmService*  _shmSvc;   //NOT owned — inyectado desde CClient
    int                 _handle;   //handle del ClipboardObject server-side

    //Cache local del texto claimed. Vive aca solo para el fast-path
    //propio (getText del mismo cliente que hizo setText). Cross-app
    //pasa via SHM.
    static const int CAPACITY = 64 * 1024;
    char* _buf;
    int   _len;
    bool  _owned;

    //Queue anti-race. Mensajes no-esperados que llegan mientras
    //getText bloquea esperando EVENT_CLIPBOARD_DATA.
    static const int PENDING_MAX = 16;
    mkfree_msg _pending[PENDING_MAX];
    int        _head, _tail;
    void       pendingPush(const mkfree_msg& m);
    mkfree_msg pendingPop();
    bool       pendingEmpty() const { return _head == _tail; }
};

#endif
