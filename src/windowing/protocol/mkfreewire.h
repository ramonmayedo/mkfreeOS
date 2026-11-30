#ifndef MKFREEWIRE_H
#define MKFREEWIRE_H

//===== Envelope =============================================================
//Wire format del protocolo mkfree cliente<->server sobre socket AF_LOCAL.
//Ambos extremos leen/escriben este struct directo por send/recv — cambiar
//su layout rompe el protocolo. El sender_pid lo rellena el kernel cuando
//se usa via msgsnd; en socket send el caller lo pone 0.
//
//NOTA: `long mtype` como primer campo es intencional — el mismo struct
//se reutiliza como payload de POSIX msgsnd/msgrcv (SysV msgbuf espera
//long primero). Ver library/code/sys_msg.cc para ese caso.
struct mkfree_msg {
    long mtype;         //cmd (csCreateObject, csCommandObject, esEvent, ...)
    int  sender_pid;
    int  parameter1;
    int  parameter2;
};

//===== Fase 2: wire genérico de lifecycle de objetos ========================
//csCreateObject(p1=type, p2=payloadSize)  → esObjectCreated(p1=handle, p2=extraSize)
//csDestroyObject(p1=handle)                → sin reply (fire-and-forget)
//Ver eObjectType para los valores de `type`.
//
//Los opcodes csCommandObject / eWindowOpcode / eClipboardOpcode / eDebugOpcode
//viven en commands.h.

enum eObjectType {
    OBJECT_WINDOW             = 1,
    OBJECT_TIMER              = 2,
    OBJECT_CLIPBOARD          = 3,   //F4 — handle per-cliente al clipboard singleton
    OBJECT_DEBUG_SUBSCRIPTION = 4,   //F5 — handle per-cliente a subscription en debug bus
    OBJECT_EVENT_QUEUE        = 5,   //F6 — canal server→cliente unificado
    OBJECT_DEBUG_BUFFER       = 6,   //Debug SHM ring per-producer (fase SHM debug)
    //Futuros: OBJECT_SURFACE.
};

//===== Handshake extendido =================================================
//csCreateConnection lleva un payload de flags que indica al server que objetos
//pre-crear (Clipboard SIEMPRE, DebugSubscription si el cliente lo pide). El
//reply devuelve todos los handles de una — el cliente asi evita cualquier sync
//request-reply posterior (que seria vulnerable a race con esEvent async).
enum eHandshakeFlags {
    HS_WANT_DEBUG_SUB = 1 << 0,   //pre-crear DebugSubscriptionObject
    //Futuros: HS_WANT_DEBUG_BUF (no aplica hoy — necesita shmkey del cliente).
};

struct HandshakeFlags {
    unsigned int flags;
};

struct HandshakeReply {
    int eventHandle;       //siempre valido — canal esEvent server→cliente
    int clipboardHandle;   //siempre valido
    int debugSubHandle;    //-1 si el cliente no pidio HS_WANT_DEBUG_SUB
    int screenWidth;       //maximizedRect.width() — cliente calcula shmBytes
    int screenHeight;      //maximizedRect.height()
};

//Payload de csCreateObject(OBJECT_TIMER). El wid es la ventana destino de
//los TimerEvent que dispara el timer.
struct CreateTimerPayload {
    int wid;
    int intervalMs;   //siempre positivo
    int periodic;     //0 o 1
};

//Payload de csCreateObject(OBJECT_WINDOW). El cliente crea el SHM y pasa
//la key al server para que haga attach. x/y/w/h = client area deseada.
struct CreateWindowPayload {
    int x, y, w, h;  //client area (sin decoracion)
    int keyShared;    //shmkey del segmento creado por el cliente
    int shmBytes;     //tamaño total del segmento
};

//Payload de esObjectCreated cuando type == OBJECT_WINDOW. El cliente ya
//tiene el SHM mapeado (lo creo el); el server solo confirma geometria util.
//El handle == wid va en mkfree_msg.parameter1; este payload va a continuacion.
struct WindowCreatedPayload {
    int sharedPtr;      //direccion del server tras su attach (ver EVENT_RESIZE_REQUEST)
    int usableWidth;    //client area (sin decoracion)
    int usableHeight;
    int stride;
};

//===== Debug SHM ring (fase SHM debug) ======================================
//csCreateObject(OBJECT_DEBUG_BUFFER, sizeof(CreateDebugBufferPayload)):
//  App aloca SHM (shmget IPC_PRIVATE), inicializa DebugRingHeader en offset 0,
//  pasa shmkey+capacity+slotSize al server. Server registra + notifica
//  subscribers via EVENT_DEBUG_BUFFER_ADD. Reply: esObjectCreated con handle.
struct CreateDebugBufferPayload {
    int shmkey;      //SHM del ring
    int capacity;    //num slots
    int slotSize;    //bytes por slot (>= sizeof(DebugEvent))
};

//Header del ring en SHM (offset 0). Slots empiezan en offset sizeof(header).
//Cada slot = DebugEvent (32 B) + bytes de texto hasta slotSize.
//producer_seq monotonic — consumidor calcula slot = seq % capacity.
//Si seq consumidor lag > capacity → slots viejos sobreescritos (lost events).
struct DebugRingHeader {
    unsigned int magic;         //'MFDB' = 0x4D464442
    unsigned int capacity;
    unsigned int slotSize;
    volatile unsigned int producer_seq;
};

#define DEBUG_RING_MAGIC 0x4D464442u

//===== F6-incremental: EventObject kinds ===================================
//Migracion incremental: los kinds listados aqui van via esEvent (canal
//unificado del EventObject). Los demas eventos server→cliente siguen como
//opcodes es* directos hasta migrarse uno por uno.
//
//IMPORTANTE: los valores empiezan en 0x100 para no colisionar con eCommandServer.
//El widgetroot despacha en un mismo switch (int cmd) tanto opcodes es*
//legacy (via recv directo) como kinds EVENT_* (recvServerMsg desempaqueta
//esEvent y retorna kind como cmd transparentemente). Mismo valor entero en
//dos `case` labels es un error de compilacion.
enum eEventKind {
    EVENT_CLICK_DOWN  = 0x100,   //p1=x, p2=y
    EVENT_CLICK_UP    = 0x101,   //p1=x, p2=y
    EVENT_MOUSE_MOVE  = 0x102,   //p1=x, p2=y  (hot-path, 60+ Hz al arrastrar)
    EVENT_MOUSE_WHEEL = 0x103,   //p1=dz, p2=0
    EVENT_KEY_DOWN    = 0x104,   //p1=codepoint, p2=(keycode<<16)|(mods&0xFFFF)
    EVENT_KEY_UP      = 0x105,   //idem
    EVENT_WAKE        = 0x106,   //p1=0, p2=0 — rebote de csWake para despertar recv() bloqueado
    EVENT_RESIZE_REQUEST = 0x107,//p1=wid, p2=sharedPtr; extra=SurfaceGeometry(16 B)
    EVENT_CLIPBOARD_DATA = 0x108,//p1=shmkey, p2=len (0/0 = clipboard vacio)
    EVENT_CLIPBOARD_LOST = 0x109,//p1=0, p2=0
    EVENT_DEBUG_BUFFER_ADD    = 0x10A,   //p1=shmkey, p2=capacity; extra=int slotSize + int producer_pid (8B)
    EVENT_DEBUG_BUFFER_REMOVE = 0x10B,   //p1=shmkey, p2=0
    EVENT_DEBUG_TICK          = 0x10C,   //p1=shmkey, p2=0 (dato nuevo en ese ring)
    EVENT_TIMER               = 0x10D,   //p1=timerId, p2=0 (server-side timer dispara)
    EVENT_WINDOW_CLOSED       = 0x10E,   //p1=wid, p2=0 — cliente debe llamar exit()
    EVENT_SWAP_READY          = 0x10F,   //p1=wid, p2=0 — server commitó resize; cliente puede copiar al back slot
};

//===== Layout del SHM de ventana ============================================
//[ShmWindowHeader 16B][Slot0: slotBytes][Slot1: slotBytes]
//slotBytes = screenW * screenH * 4 (por slot). El cliente crea el SHM con
//sizeof(ShmWindowHeader) + 2*slotBytes. `front` indica el slot activo:
//  - Normal: cliente escribe a slot[front]; server lee slot[front].
//  - Resize: cliente escribe a slot[1-front] (back), server lo promueve
//    haciendo front = 1-front via WINDOW_SWAP_BUFFER.
struct ShmWindowHeader {
    volatile int front;   //0 o 1 — indice del slot que lee el server
    int slotBytes;        //bytes por slot = screenW * screenH * 4
    int _pad[2];          //alineacion 16B
};

//Header contiguo al inicio del payload de esEvent.
struct EventHeader {
    int kind;   //eEventKind
    int p1;
    int p2;
};

#endif
