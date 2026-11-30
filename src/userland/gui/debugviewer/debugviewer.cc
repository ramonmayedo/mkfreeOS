/*Copyright (C) 2019  Ramón Mayedo Morales (mkfreeos@gmail.com)

Debug Viewer — subscribe al debug event bus del windowserver y muestra
los eventos recibidos. Reemplazo visual de printf para apps windowed
(cclient cierra fd 0/1/2 post-attach).

Fase SHM: los eventos ya no viajan por socket — cada app tiene su propio
SHM ring, y el viewer:
  - Recibe EVENT_DEBUG_BUFFER_ADD(shmkey, capacity)+extras(slotSize,pid)
    cuando una app crea su ring. Hace shmat y guarda mapping.
  - Recibe EVENT_DEBUG_BUFFER_REMOVE(shmkey) cuando la app se va. shmdt.
  - Recibe EVENT_DEBUG_TICK(shmkey) cuando la app publico un evento nuevo.
    Drena todos los slots pendientes desde consumer_seq.
*/

#include <GClient/GClient.h>
#include <basics/debugevent.h>
#include <widget/window/gwindowwidget.h>
#include <widget/window/widgetroot.h>
#include <widget/text/gtextbox.h>
#include <widget/layout/verticallayout.h>
#include <basics/font.h>
#include <Services/WindowServer.h>
#include <mkfreewire.h>
#include <sys/shm.h>
#include <sys/socket.h>
#include <stdio.h>
#include <string.h>

//Buffer estatico del log (mismo cap que GTextEditor). Cuando se llena,
//se descarta la primera mitad (roll simple, sin ring buffer).
static const int LOG_CAP = 2048;
static char      logBuf[LOG_CAP];
static int       logLen = 0;

//Referencias al widget/window/client — necesarias en el callback estatico
//del message handler. Simple porque solo hay una instancia.
static GTextBox*      gLog    = 0;
static GWindowWidget* gWindow = 0;
static CClient*       gClient = 0;

//Registry local de rings montados. Un ring por app productora.
struct RingEntry {
    int          shmkey;       //0 = slot libre
    void*        ptr;
    int          capacity;
    int          slotSize;
    unsigned int consumer_seq;
};
static const int MAX_RINGS = 16;
static RingEntry gRings[MAX_RINGS];

static RingEntry* findRing(int shmkey) {
    for (int i = 0; i < MAX_RINGS; i++)
        if (gRings[i].shmkey == shmkey) return &gRings[i];
    return 0;
}

static RingEntry* allocRingSlot() {
    for (int i = 0; i < MAX_RINGS; i++)
        if (gRings[i].shmkey == 0) return &gRings[i];
    return 0;
}

static const char* severityName(unsigned int sev) {
    switch (sev) {
        case dsvTrace: return "TRACE";
        case dsvInfo:  return "INFO ";
        case dsvWarn:  return "WARN ";
        case dsvError: return "ERROR";
        default:       return "?    ";
    }
}

static const char* channelName(unsigned int ch) {
    switch (ch) {
        case dchLog:    return "log   ";
        case dchPaint:  return "paint ";
        case dchDamage: return "damage";
        case dchLayout: return "layout";
        case dchIPC:    return "ipc   ";
        case dchPerf:   return "perf  ";
        case dchInput:  return "input ";
        case dchWindow: return "window";
        default:        return "??    ";
    }
}

static void appendLog(const DebugEvent& hdr, const char* text) {
    //Formato: "[HH:MM:SS.mmm][SEVERITY][channel][pid=P tid=T wid=W] text\n"
    unsigned int ms = hdr.timestampMs;
    unsigned int hh = (ms / 3600000u) % 24u;
    unsigned int mm = (ms / 60000u) % 60u;
    unsigned int ss = (ms / 1000u) % 60u;
    unsigned int ml = ms % 1000u;
    char line[600];
    snprintf(line, sizeof(line),
             "[%02u:%02u:%02u.%03u][%s][%s][pid=%d tid=%d wid=%d] %s\n",
             hh, mm, ss, ml,
             severityName(hdr.severity), channelName(hdr.channel),
             hdr.pid, hdr.tid, hdr.windowId, text ? text : "");
    line[sizeof(line) - 1] = 0;
    int lineLen = strlen(line);
    if (logLen + lineLen >= LOG_CAP) {
        int drop = LOG_CAP / 2;
        while (drop < logLen && logBuf[drop] != '\n') drop++;
        if (drop < logLen) drop++;
        int remaining = logLen - drop;
        for (int i = 0; i < remaining; i++) logBuf[i] = logBuf[drop + i];
        logLen = remaining;
    }
    if (lineLen >= LOG_CAP) lineLen = LOG_CAP - 1;
    for (int i = 0; i < lineLen; i++) logBuf[logLen + i] = line[i];
    logLen += lineLen;
    logBuf[logLen] = 0;
    if (gLog) gLog->setText(logBuf);
}

//Drena todos los slots pendientes de un ring desde consumer_seq hasta
//producer_seq. Si el gap excede capacity, reporta "N events lost" y salta
//al inicio de la ventana actual (los slots viejos ya se sobreescribieron).
static void drainRing(RingEntry* r) {
    if (!r || !r->ptr) return;
    DebugRingHeader* h = (DebugRingHeader*) r->ptr;
    if (h->magic != DEBUG_RING_MAGIC) return;
    unsigned int prod = h->producer_seq;
    if (prod == r->consumer_seq) return;
    unsigned int start = r->consumer_seq;
    unsigned int gap   = prod - start;
    if (gap > (unsigned int) r->capacity) {
        //Slots viejos sobreescritos — reportar pérdida y saltar a la ventana viva.
        unsigned int lost = gap - (unsigned int) r->capacity;
        char msg[64];
        snprintf(msg, sizeof(msg), "(debug ring: %u events lost)", lost);
        DebugEvent stub;
        stub.version     = DEBUG_EVENT_VERSION;
        stub.flags       = 0;
        stub.channel     = dchLog;
        stub.severity    = dsvWarn;
        stub.pid         = 0;
        stub.tid         = 0;
        stub.windowId    = 0;
        stub.timestampMs = 0;
        stub.payloadLen  = strlen(msg);
        appendLog(stub, msg);
        start = prod - (unsigned int) r->capacity;
    }
    for (unsigned int seq = start; seq != prod; seq++) {
        int slot = (int)(seq % (unsigned int) r->capacity);
        const char* slotPtr = (const char*) r->ptr
                              + sizeof(DebugRingHeader)
                              + slot * r->slotSize;
        DebugEvent hdr;
        {
            const char* src = slotPtr;
            char* dst = (char*) &hdr;
            for (int i = 0; i < (int) sizeof(DebugEvent); i++) dst[i] = src[i];
        }
        int textLen = (int) hdr.payloadLen;
        if (textLen < 0) textLen = 0;
        int maxTextInSlot = r->slotSize - (int) sizeof(DebugEvent);
        if (textLen > maxTextInSlot) textLen = maxTextInSlot;
        char textBuf[513];
        int copy = textLen < (int) sizeof(textBuf) - 1
                 ? textLen : (int) sizeof(textBuf) - 1;
        if (copy > 0) {
            const char* src = slotPtr + sizeof(DebugEvent);
            for (int i = 0; i < copy; i++) textBuf[i] = src[i];
        }
        textBuf[copy] = 0;
        appendLog(hdr, textBuf);
    }
    r->consumer_seq = prod;
}

//Handler custom del GWindowWidget: procesa EVENT_DEBUG_BUFFER_ADD/REMOVE/TICK.
//Otros cmds no manejados → fall-through.
static bool onCustomMessage(void* /*userData*/, int cmd, int p1, int p2) {
    if (cmd == EVENT_DEBUG_BUFFER_ADD) {
        //Extras: int slotSize, int pid (8B) — se dejaron en el socket por
        //recvServerMsg (que solo drena EventHeader). Los sacamos aca.
        int extras[2] = { 0, 0 };
        recv(gClient->fd(), extras, sizeof(extras), 0);
        int shmkey = p1, capacity = p2, slotSize = extras[0]; //pid = extras[1]
        if (shmkey <= 0 || capacity <= 0 || slotSize <= 0) return true;
        if (findRing(shmkey)) return true;   //idempotente
        RingEntry* r = allocRingSlot();
        if (!r) return true;   //sin slots — descartar
        void* ptr = shmat(shmkey, 0, 0);
        if (!ptr || ptr == (void*) -1) return true;
        r->shmkey       = shmkey;
        r->ptr          = ptr;
        r->capacity     = capacity;
        r->slotSize     = slotSize;
        r->consumer_seq = 0;
        //Drena lo que haya al momento del add (por si la app ya emitio).
        drainRing(r);
        return true;
    }
    if (cmd == EVENT_DEBUG_BUFFER_REMOVE) {
        RingEntry* r = findRing(p1);
        if (r) {
            //Drenar lo que quede antes de desmontarlo.
            drainRing(r);
            shmdt(r->ptr);
            r->shmkey = 0;
            r->ptr    = 0;
        }
        return true;
    }
    if (cmd == EVENT_DEBUG_TICK) {
        RingEntry* r = findRing(p1);
        if (r) drainRing(r);
        return true;
    }
    return false;
}

int main(int argc, char* argv[]) {
    (void) argc; (void) argv;

    //Pedir DebugSubscriptionObject pre-creado en el handshake — asi
    //client.debugSubscribe() es fire-and-forget sin sync recv (evita race
    //con esEvent async que se disparan tras window.show()).
    GClient client(HS_WANT_DEBUG_SUB);
    GWindowWidget window(60, 60, 640, 420);
    window.setTitle("Debug Viewer");
    //Sin esto, wind->iconPath queda vacio → server::getIcon("") retorna NULL
    //→ WindowService::showWindow skip addApp → toolbar no registra icono.
    window.setIconPath("a/icons/debug.png");

    Gfont* font = new Gfont();
    GTextBox* log = new GTextBox(0, 0, 0, 0);
    log->setFont(font);
    log->setStretchFactor(1);
    log->setText("(waiting for debug events...)\n");

    window.setLayout(new VerticalLayout(0));
    window.addChild(log);
    window.attach(&client);

    //Publicar refs para el callback + setup del message handler.
    gLog    = log;
    gWindow = &window;
    gClient = &client;
    window.setMessageHandler(onCustomMessage, 0);

    window.show();

    //Suscribirse al bus tras show (fd activo). El server envia un burst
    //de EVENT_DEBUG_BUFFER_ADD por cada app ya activa (catch-up).
    client.debugSubscribe();

    window.run();

    client.debugUnsubscribe();
    return 0;
}
