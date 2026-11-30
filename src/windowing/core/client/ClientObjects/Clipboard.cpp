#include "Clipboard.h"
#include <CClient/CClient.h>
#include <memory.h>
#include <interface/IClientShmService.h>
#include <commands.h>                         //CLIPBOARD_CLAIM / CLIPBOARD_REQUEST
#include <Services/WindowServer.h>    //eCommandServer enum

Clipboard::Clipboard(CClient* client, IClientShmService* shmSvc)
    : _client(client), _shmSvc(shmSvc),
      _handle(client ? client->clipboardHandle() : -1),
      _buf(0), _len(0), _owned(false),
      _head(0), _tail(0) {
    //Handshake extendido: el ClipboardObject se pre-crea en el handshake del
    //CClient. Solo copiamos el handle ya conocido — sin sync recv (evita race
    //con esEvent async).
}

Clipboard::~Clipboard() {
    delete[] _buf;
    //Sin csDestroyObject explicito: al cerrar la conexion, closeAll libera
    //el ClipboardObject via HandleTable → destroy → onClientDisconnect.
}

//----- queue anti-race ------------------------------------------------------

void Clipboard::pendingPush(const mkfree_msg& m) {
    int next = (_tail + 1) % PENDING_MAX;
    if (next == _head) return;   //cola llena — descartar silenciosamente
    _pending[_tail] = m;
    _tail = next;
}

mkfree_msg Clipboard::pendingPop() {
    mkfree_msg m = _pending[_head];
    _head = (_head + 1) % PENDING_MAX;
    return m;
}

bool Clipboard::tryPopPending(mkfree_msg* out) {
    if (pendingEmpty()) return false;
    *out = pendingPop();
    return true;
}

//----- ownership + wire (SHM: bytes viajan por shmget/shmat) ---------------

void Clipboard::setText(int wid, const char* text, int len) {
    if (!_buf) _buf = new char[CAPACITY];
    if (len < 0) len = 0;
    if (len > CAPACITY) len = CAPACITY;
    memcpy(_buf, text, len);
    _len   = len;
    _owned = true;
    if (!_client || _handle < 0) return;

    //Crear SHM local y volcar los bytes. Luego detach — el server hara
    //attach despues del CLAIM y mantendra el segmento vivo. shmkey=0
    //cuando len=0 (clipboard "vacio").
    int shmkey = 0;
    if (len > 0 && _shmSvc) {
        IClientSharedMemory* seg = _shmSvc->create(len);
        if (seg) {
            char* dst = (char*) seg->data();
            memcpy(dst, text, len);
            shmkey = seg->key();
            seg->detach();
            delete seg;
        }
    }
    int payload[3] = { wid, shmkey, len };
    _client->sendCommand(_handle, CLIPBOARD_CLAIM, payload, sizeof(payload));
}

int Clipboard::getText(int wid, char* outBuf, int maxLen) {
    //Shortcut: si somos owner, responder local — evita deadlock por
    //auto-referencia y ahorra el roundtrip.
    if (_owned) {
        int n = _len < maxLen ? _len : maxLen;
        if (outBuf) for (int i = 0; i < n; i++) outBuf[i] = _buf[i];
        return _len;
    }
    if (!_client || _handle < 0) return 0;
    _client->sendCommand(_handle, CLIPBOARD_REQUEST, &wid, sizeof(wid));

    //Loop de espera con queue anti-race — cualquier mensaje que no sea
    //EVENT_CLIPBOARD_DATA se encola para recvServerMsg posterior. Usamos
    //recvServerMsg (no recv directo) porque el evento viene wrapped en
    //esEvent — recvServerMsg desempaqueta el EventHeader transparente.
    while (true) {
        int cmd, p1, p2;
        if (!_client->recvServerMsg(&cmd, &p1, &p2)) return 0;
        if (cmd == EVENT_CLIPBOARD_DATA) {
            int shmkey = p1;
            int len    = p2;
            if (shmkey <= 0 || len <= 0 || !_shmSvc) return 0;
            IClientSharedMemory* seg = _shmSvc->attach(shmkey);
            if (!seg) return 0;
            int toRead = len < maxLen ? len : maxLen;
            if (toRead > 0 && outBuf)
                memcpy(outBuf, seg->data(), toRead);
            seg->detach();
            delete seg;
            return len;
        }
        //Encolar como mkfree_msg sintetico (mtype = cmd ya resuelto).
        //recvServerMsg::popPending devuelve cmd/p1/p2 directo sin re-unwrap.
        mkfree_msg synthetic = { cmd, 0, p1, p2 };
        pendingPush(synthetic);
    }
}

void Clipboard::onLost() {
    _owned = false;
    _len   = 0;
}
