#ifndef DEBUGEVENT_H
#define DEBUGEVENT_H
#include <stdint.h>   //uint16_t/uint32_t/int32_t — tamanos fijos portables

//Wire estructurado del bus de debug entre clientes GUI y el windowserver.
//Reemplaza printf en apps windowed (que cierran fd 0/1/2).
//
//Fase SHM: cada app-productor tiene su propio SHM ring (DebugBufferObject).
//El producer escribe DebugEvent + text en el ring, incrementa producer_seq,
//envia DEBUG_NOTIFY. El server broadcast EVENT_DEBUG_TICK a subscribers,
//que hacen shmat del ring y drenan slots. Los BYTES del evento no viajan
//por el socket.
//
//La subscripcion lleva DebugSubscribeMask para futuro filtro; hoy el filtro
//se aplica client-side (el server no toca los bytes).

//Version del wire — bump si cambia el layout del DebugEvent. El server
//rechaza (o ignora) eventos con version distinta.
#define DEBUG_EVENT_VERSION      2

//Tamano maximo total del payload (DebugEvent + text/struct binaria).
//4KB alcanza para logs largos + estructuras richas. Definido global — no
//limites arbitrarios ad-hoc.
#define MAX_DEBUG_PACKET         4096

//Canales como BITFIELD directo (no ordinal). Asi:
//   - Insertar/reordenar canales no cambia bits existentes.
//   - Filtro server-side es un simple `mask & channel` (sin shift).
//   - Suscribir a varios canales: `dchLog | dchPaint | dchDamage`.
//Max 32 canales con uint32 — mucho margen (hoy usamos 8).
enum eDebugChannel {
    dchLog     = 1u << 0,   //logs libres de app o server (uso general)
    dchPaint   = 1u << 1,   //eventos del pipeline de paint
    dchDamage  = 1u << 2,   //rects de invalidate
    dchLayout  = 1u << 3,   //setBounds, doLayout cascadas
    dchIPC     = 1u << 4,   //recv/send counts, tipos de mensajes
    dchPerf    = 1u << 5,   //FPS, frame time, contadores de allocations
    dchInput   = 1u << 6,   //mouse/key events
    dchWindow  = 1u << 7    //create/destroy/show/hide lifecycle
};

enum eDebugSeverity {
    dsvTrace   = 0,
    dsvInfo    = 1,
    dsvWarn    = 2,
    dsvError   = 3
};

//Flags del evento. 16 bits — reservar los altos para extensiones futuras.
enum eDebugEventFlag {
    defBinary    = 0x0001,   //payload es struct binaria (no texto UTF-8)
    defReplay    = 0x0002,   //re-enviado desde ring buffer (Fase H.3)
    defTruncated = 0x0004    //payload cortado por MAX_DEBUG_PACKET
};

//Header estructurado v2. Tamanos EXPLICITOS via stdint — el wire NO puede
//depender de la arquitectura del compilador (si mkfreeOS agrega soporte
//64-bit en el futuro, las apps compiladas en 32-bit siguen leyendo el
//mismo layout via el bus). Layout definido:
//  - version/flags: 2 + 2 = 4 bytes
//  - channel/severity: 4 + 4 = 8 bytes
//  - pid/tid/windowId: 4 + 4 + 4 = 12 bytes
//  - timestampMs + payloadLen: 4 + 4 = 8 bytes
//Total: 32 bytes exactos, todos aligned a 4 (sin padding implicito).
//
//Nota: timestampMs es uint32_t (no uint64_t) — evita __udivdi3 en
//freestanding y suficiente para debug (wrap ~49 dias, uso tipico es delta
//entre eventos, no absoluto desde epoch).
struct DebugEvent {
    uint16_t version;      //= DEBUG_EVENT_VERSION
    uint16_t flags;        //bitfield eDebugEventFlag
    uint32_t channel;      //eDebugChannel
    uint32_t severity;     //eDebugSeverity
    int32_t  pid;          //client-fills via getpid(); -1 = server-side event
    int32_t  tid;          //client-fills via pthread_self()
    int32_t  windowId;     //-1 = no asociado a ventana
    uint32_t timestampMs;  //server-fills via getMonotonicMs() — wrap ~49d
    uint32_t payloadLen;   //bytes que siguen (texto UTF-8 o struct binaria)
};

//Bytes maximos del texto/payload variable tras el header.
#define MAX_DEBUG_TEXT           (MAX_DEBUG_PACKET - (int) sizeof(DebugEvent))

//Subscription mask — el cliente la envia como payload de csDebugSubscribe
//para filtrar eventos server-side. Reduce trafico + carga del viewer.
//Tamanos fijos (stdint) por el mismo motivo que DebugEvent — el wire no
//puede depender de la arquitectura.
struct DebugSubscribeMask {
    //Bitfield de canales que interesan. Bit N corresponde a eDebugChannel N.
    //0xFFFFFFFF = todos.
    uint32_t channelMask;
    //Severidad minima: eventos con severity < minSeverity se dropean.
    //dsvTrace (0) = todos; dsvError (3) = solo errores.
    uint32_t minSeverity;
};

#endif
