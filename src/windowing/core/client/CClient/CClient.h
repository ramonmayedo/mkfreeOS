/*Copyright (C) 2019  Ramón Mayedo Morales (mkfreeos@gmail.com)

This program is free software: you can redistribute it and/or modify
it under the terms of the GNU General Public License as published by
the Free Software Foundation, either version 3 of the License, or
(at your option) any later version.

This program is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU General Public License for more details.

You should have received a copy of the GNU General Public License
along with this program.  If not, see <http://www.gnu.org/licenses/>
*/

#ifndef CCLIENT_H
#define CCLIENT_H
#include <basics/grect.h>
#include <basics/surface.h>
#include <basics/isurface.h>
#include <basics/debugevent.h>
#include <basics/idebugclienttransport.h>
#include <IClientTransport.h>
#include <Services/WindowServer.h>

class Clipboard;          //composicion — vive en client/clipboard.h
class IClientRuntime;
class IClientShmService;
class IClientSharedMemory;

//Handle opaco devuelto por createWindow — el caller decide qué hacer con
//el wid + surface (envolverlo en CWindow, usarlo directo desde un juego,
//conectarlo a un motor OpenGL, etc.).
//
//OWNERSHIP: el `surface` es owned por el caller — quien recibe el handle
//es responsable de `delete surface` (o de pasarlo a un container que lo
//owna, e.g. CWindow::setSurface). NO copiar el handle por valor y liberar
//el surface en ambas copias — es un double-free. Si en el futuro este
//handle se promociona a clase, se le borra el copy ctor.
struct WindowHandle {
    int       wid;      //-1 si fallo
    ISurface* surface;  //null si fallo. Owned por el caller.
};

//CClient: cliente del protocolo WindowServer. RESPONSABILIDAD UNICA:
//transporte + wire. Stateless respecto a ventanas — no mantiene lista de
//ventanas, ni captions, ni surfaces. Todo el estado vive en CWindow (o
//en el caller directo que reciba WindowHandle).
//
//API toolkit-agnostic: opera con primitivos (Grect, wid, ISurface) —
//nunca conoce widgets. Cualquier app (widget-based, terminal, juego,
//motor low-level) puede usar CClient directamente.
//
//Fase H: implementa IDebugClientTransport — asi las apps siguen escribiendo
//`Debug::attach(&client)` (CClient IS-A IDebugClientTransport) pero
//`Debug::` depende solo de la interfaz — testeable + swappable.
class CClient : public IDebugClientTransport {
public:
    //`handshakeFlags` — bitfield eHandshakeFlags. Se envia en el handshake y
    //el server pre-crea los objetos correspondientes (DebugSubscription si
    //HS_WANT_DEBUG_SUB). Los handles se devuelven en el mismo reply → sin
    //sync request-reply extra despues (evita races con esEvent async).
    CClient(IClientTransport* transport, IClientShmService* shmSvc,
            IClientRuntime* runtime, unsigned int handshakeFlags = 0);
    ~CClient();

    //Handles pre-establecidos en el handshake. Los usan Clipboard/debugSubscribe
    //directamente sin necesidad de un sync recv posterior.
    int clipboardHandle() const { return _clipboardHandle; }
    int debugSubHandle()  const { return _debugSubHandle; }
    //Crea una ventana en el server, monta la SHM, devuelve wid + surface.
    WindowHandle createWindow(Grect rect);
    //Destruye la ventana en el server. El caller sigue siendo responsable
    //de liberar el ISurface local que recibio en createWindow.
    void destroyWindow(int wid);
    //Muestra la ventana previamente creada.
    void show(int wid);
    //Notifica al server que una zona del bitmap del cliente cambio.
    //Semantica compositor: el cliente NO pinta la pantalla, solo dice
    //"esta zona esta danada, recomponla". Version singular — legacy,
    //conservada para callers directos (nadie en tree; WindowSurface
    //usa invalidateRects). Coste: 2 send() consecutivos.
    void invalidate(int wid, Grect& rect);
    //Batch: envia N rects danados en 1 solo mkfree_msg + 1 payload contiguo
    //(2 sends totales sin importar N). Reduce syscalls y ademas el server
    //aplica un compose real por rect via drawRectDirty (vs full-window del
    //handler singular). Safe con count<=0 (no-op).
    void invalidateRects(int wid, const Grect* rects, int count);
    //Propiedades de ventana. Todas envian el payload + ACK.
    void setCaption(int wid, const char* caption);
    void setIconPath(int wid, const char* path);
    //Opacity global de la ventana (0-255). Compositor blend si <255.
    void setOpacity(int wid, int opacity);
    //Server -> cliente: recv helpers.
    bool recvServerMsg(int* cmd, int* p1, int* p2);
    bool recvSurfaceGeometry(SurfaceGeometry* geom);
    //Non-blocking peek: ¿hay al menos un mkfree_msg listo para consumir?
    //Uso: event loops que quieren drenar toda la cola antes de repintar
    //(coalesce mouse-move burst, key repeat, etc). Nunca bloquea.
    bool hasPendingMsg() const;
    //Server-side timers (round-trip via socket).
    int  createTimer(int wid, int intervalMs, bool periodic);
    void destroyTimer(int timerId);
    //Round-trip vacio para despertar un recv() bloqueado. Uso: un timer local
    //corriendo en pthread muta widgets y llama invalidate() → wake() para que
    //el main loop procese el repaint. El server rebota EVENT_WAKE inmediato.
    //Thread-safe: send() de mkfree_msg es atomico (< PIPE_BUF).
    void wake(int wid);
    //ACK del cliente para un EVENT_RESIZE_REQUEST: server activa el pending resize.
    void sendResizeCommit(int wid, int seq);
    //Protocolo SWAP: envia WINDOW_SWAP_BUFFER al server para que flipe hdr->front.
    void swapBuffer(int wid);
    //Acceso al SHM de la ventana para construir WindowSurface con doble slot.
    char* shmBase()      const;   //base del SHM (incluye ShmWindowHeader); null si no hay SHM
    int   shmSlotBytes() const;   //bytes por slot = screenW * screenH * 4

    //Clipboard — delega en el componente `Clipboard` (composicion, owned).
    //Firmas conservadas para no cambiar el llamador (CWindowHost).
    void clipboardSetText(int wid, const char* text, int len);
    int  clipboardGetText(int wid, char* outBuf, int maxLen);
    void clipboardLost();

    //Debug event bus (Fase H). Un cliente puede suscribirse para recibir
    //eventos de OTROS clientes + auto-eventos del server. Reemplazo de
    //printf para apps windowed.
    //
    //Subscribe con filtros server-side (Fase H.2): channelMask bitfield y
    //minSeverity — el server evita broadcast de eventos que no matcheen.
    //Overload sin args = todos los canales + todas las severidades.
    void debugSubscribe();
    void debugSubscribe(unsigned int channelMask, unsigned int minSeverity);
    void debugUnsubscribe();
    //IDebugClientTransport — implementacion. Arma buffer contiguo
    //(mkfree_msg + DebugEvent + payload), rellena pid/tid/version y hace
    //UN solo send() al windowserver. `flags == defBinary` para payloads
    //binarios; 0 para texto UTF-8. Reemplaza a los antiguos debugEmit/
    //debugEmitBinary (que eran wrappers finos sobre esta logica).
    void emit(eDebugChannel channel, eDebugSeverity severity,
              int windowId, uint16_t flags,
              const void* payload, int payloadLen) override;

    //Expone las dependencias inyectadas — usadas por GClient (composition root)
    //para exponer el runtime a callers de LocalTimerService.
    IClientRuntime*    runtime()    const { return _runtime; }
    IClientShmService* shmService() const { return _shmSvc;  }

    //Helper F3: envia csCommandObject(handle, WindowCommandHeader{opcode} + extra).
    //Todos los comandos de configuracion (show/setOpacity/setCaption/etc.)
    //pasan por aqui. Fire-and-forget. Publico para que Clipboard y otros
    //helpers compuestos en CClient lo reusen.
    void sendCommand(int handle, int opcode, const void* extra, int extraLen);

    //Acceso al fd bruto — usado por Clipboard para recv() bloqueante en
    //getText y para el ctor handshake csCreateObject(OBJECT_CLIPBOARD).
    int fd() const { return _transport->fd(); }

private:
    //Inicializa el SHM ring de debug on-demand en el primer emit(). Reserva
    //~32KB (64 slots * 512B) y crea DebugBufferObject server-side. -1/0 si
    //fallo (emit hace fallback a no-op).
    void ensureDebugRing();
    //Buffer userspace sobre _transport->recv(). Elimina el double-syscall del
    //esEvent (16B envelope + 12B EventHeader llegan juntos en el kernel buffer;
    //un refill de 512B los captura de golpe; el segundo read sirve del buffer).
    int  bufferedRecv(void* buf, int size);

    char         _recvBuf[512];
    int          _recvBufLen;
    int          _recvBufPos;
    IClientTransport*   _transport;  //owned — destruido en ~CClient
    IClientShmService*  _shmSvc;     //NOT owned — inyectado
    IClientRuntime*     _runtime;    //NOT owned — inyectado
    Clipboard*          _clipboard;  //owned
    //Handshake-establecidos. -1 si el server no los pre-creo (ej: la app no
    //pidio HS_WANT_DEBUG_SUB → _debugSubHandle queda en -1).
    int         _eventHandle;      //EventObject — desempaquetar esEvent
    int         _clipboardHandle;  //ClipboardObject — usado por Clipboard
    int         _debugSubHandle;   //DebugSubscriptionObject — usado por debugSubscribe
    int         _screenWidth;      //de HandshakeReply — para calcular shmBytes en createWindow
    int         _screenHeight;
    //Debug SHM ring (fase SHM debug). Lazy — creado en el primer emit().
    //_debugBufHandle == -1 hasta entonces. Producer escribe en _ringPtr
    //(header + slots), bumps _ringSeq, envia DEBUG_NOTIFY al server.
    int                  _debugBufHandle;
    void*                _ringPtr;       //base del SHM en este proceso
    IClientSharedMemory* _windowSeg;     //owned — SHM de la ventana; destruido en ~CClient
    int                  _slotBytes;     //bytes por slot del SHM doble de la ventana
    IClientSharedMemory* _debugRingSeg;  //owned — destruido en ~CClient
    int                  _ringShmkey;
    int                  _ringCapacity;  //num slots
    int                  _ringSlotSize;  //bytes por slot
    unsigned int         _ringSeq;       //cache local del header.producer_seq
};
#endif
