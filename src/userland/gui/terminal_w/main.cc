//Terminal windowed: corre como cliente del windowserver, ventana en el desktop.
//Para modo standalone (framebuffer directo) ver userland/terminal/terminal.cc.

#include "../../system/terminal/terminal.h"
#include <input.h>   //KeyCode enum (KEY_UP/DOWN/LEFT/RIGHT)
#include <mkfreewire.h>  //EVENT_KEY_DOWN/UP (kinds del EventObject F6-incremental)
#include <GClient/GClient.h>
#include <ClientObjects/LocalTimerService.h>
#include <ClientObjects/WindowSurface.h>
#include <ClientObjects/CWindow.h>
#include <basics/canvasPainter.h>
#include <basics/gbitmap.h>
#include <basics/surface.h>
#include <unistd.h>
#include <conio.h>
#include <pthread.h>
#include <sys/socket.h>

//Simbolo global requerido por CWindow::flush() / flushRect() internamente.
CClient* application = 0;

//---- WindowserverRenderer --------------------------------------------------
//La ventana se crea en el constructor (con w, h explicitos) para que
//window->wid este disponible antes de terminal.initialize(), que a su vez
//llama WindowTimerService::addTimer() → CClient::createTimer() (necesita wid).

class WindowserverRenderer : public ITerminalRenderer {
public:
    WindowserverRenderer(int x, int y, int w, int h)
        : client(0), window(0), _surface(0) {
        client = new GClient();
        application = client;
        window = new CWindow(x, y, w, h);
        window->caption  = "terminal";
        window->iconPath = "a/cons.png";
        window->attach(client);   //createWindow + setSurface + caption + icon
        client->setOpacity(window->wid, 230);   //~78% opaco (test transparencia)
        window->show();
        _surface = window->getSurface();
    }
    ~WindowserverRenderer() override {}

    int* initialize(int w, int h) override {
        (void) w; (void) h;   //dims reales via surface accessors
        return (int*) _surface->data();
    }

    //Un flush del terminal = "end of frame" — invalidate + present juntos.
    //WindowSurface acumula el rect en su DamageRegion y lo envia (coalesce
    //con otros que se hayan encolado en el mismo tick).
    void flush(int x, int y, int w, int h) override {
        Grect r(x, y, w, h);
        _surface->invalidate(r);
        _surface->present();
    }

    CClient* getClient() const { return client; }

    //Geometria del slice — el terminal.init() la usa para width/height/stride.
    int surfaceWidth()  const { return _surface->width();  }
    int surfaceHeight() const { return _surface->height(); }
    int surfaceStride() const { return _surface->stride(); }

    //Reconstruye el WindowSurface con el nuevo ptr + geometria enviados por
    //el server tras un resize. El anterior se libera dentro de setSurface.
    void onResize(int* pixels, SurfaceGeometry geom) {
        WindowSurface* fresh = new WindowSurface(client, window->wid, pixels,
                                                 geom.width, geom.height, geom.stride);
        window->setSurface(fresh);
        _surface = fresh;
    }

private:
    CClient*  client;
    CWindow*  window;
    ISurface* _surface;
};

//---- ClientLocalTimerAdapter -----------------------------------------------
//Adaptador ITimerService que corre timers en threads del cliente (pthreads).
//NO hay round-trip al windowserver. El motor Terminal ve un ITimerService y
//no sabe que corre local. LocalTimerService es un servicio autocontenido
//(sin CClient) — la app instancia uno directo.
//
//Los callbacks (Terminal::toggleCursor / flushDirty) toman drawMutex
//internamente (verificado en terminal_engine.cpp:196,414), asi que correr
//desde el thread del timer es seguro.

class ClientLocalTimerAdapter : public ITimerService {
public:
    explicit ClientLocalTimerAdapter(IClientRuntime* rt) : _timers(rt) {}
    int addTimer(int intervalMs, TimerCallback cb, void* arg, bool periodic) override {
        //TimerCallback y LocalTimerService::TimerFn tienen la misma firma
        //(void(*)(void*)). El cast es puramente sintactico.
        return _timers.addTimer(intervalMs,
                                (LocalTimerService::TimerFn) cb,
                                arg, periodic);
    }
    void cancelTimer(int id) override { _timers.cancelTimer(id); }
private:
    LocalTimerService _timers;
};

//---- WindowserverInput -----------------------------------------------------
//Recibe eventos del server via socket en lugar de dev/input/keyboard0.
//Drena mensajes no-clave para mantener el buffer del socket vacio.

class WindowserverInput : public ITerminalInput {
public:
    WindowserverInput(WindowserverRenderer* r) : rend(r) {}
    bool pollEvent(TerminalEvent* ev) override {
        CClient* c = rend->getClient();
        if (!c) return false;
        do {
            int cmd, p1, p2;
            if (!c->recvServerMsg(&cmd, &p1, &p2)) return false;
            if (cmd == EVENT_KEY_DOWN) {
                //Wire: p1 = codepoint Unicode, p2 = (keycode<<16)|modifiers.
                unsigned int cp   = (unsigned int) p1;
                unsigned int kc   = ((unsigned int) p2) >> 16;
                unsigned int mods = ((unsigned int) p2) & 0xFFFF;
                //Flechas fisicas -> SpecialKey event (sin colision con texto).
                switch (kc) {
                    case KEY_UP:    ev->type = TERM_EVENT_SPECIAL;
                                    ev->special.keyId = SK_UP;
                                    ev->special.modifiers = mods; return true;
                    case KEY_DOWN:  ev->type = TERM_EVENT_SPECIAL;
                                    ev->special.keyId = SK_DOWN;
                                    ev->special.modifiers = mods; return true;
                    case KEY_LEFT:  ev->type = TERM_EVENT_SPECIAL;
                                    ev->special.keyId = SK_LEFT;
                                    ev->special.modifiers = mods; return true;
                    case KEY_RIGHT: ev->type = TERM_EVENT_SPECIAL;
                                    ev->special.keyId = SK_RIGHT;
                                    ev->special.modifiers = mods; return true;
                    default: break;
                }
                if (cp == 0xFFFFFFFFu) continue;   //no-caracter ni flecha
                if (cp > 0xFF) cp = '?';            //font solo cubre Latin-1
                ev->type               = TERM_EVENT_KEY_DOWN;
                ev->keyboard.key       = (int) cp;
                ev->keyboard.modifiers = mods;
                return true;
            }
            if (cmd == EVENT_KEY_UP) continue;   //terminal ignora key release por ahora
            if (cmd == EVENT_WINDOW_CLOSED) {
                ev->type = TERM_EVENT_CLOSE;
                return true;
            }
            if (cmd == EVENT_RESIZE_REQUEST) {
                //ACK protocol. p1=wid, p2=sharedPtr. Lee SurfaceGeometry con seq.
                //Fill uniforme (bg del terminal) respetando stride — todos los
                //bytes son el mismo color, sin importar la cross-contamination
                //con el layout viejo. Compositor blit color plano hasta que el
                //redraw completo del contenido pinte encima.
                SurfaceGeometry geom;
                if (!c->recvSurfaceGeometry(&geom)) return false;
                int* pixels = (int*) p2;
                int bgColor = 0x00101828;
                for (int y = 0; y < geom.height; y++) {
                    int* row = pixels + y * geom.stride;
                    for (int x = 0; x < geom.width; x++) row[x] = bgColor;
                }
                //Commit — server activa el pending (dims, painter, damage).
                c->sendResizeCommit(p1, geom.seq);
                rend->onResize(pixels, geom);
                ev->type          = TERM_EVENT_RESIZE;
                ev->resize.width  = geom.width;
                ev->resize.height = geom.height;
                ev->resize.stride = geom.stride;
                return true;
            }
            //Otros cmds no manejados (EVENT_TIMER del server, futuros): drenaje
            //silencioso — el terminal usa LocalTimerService para su clock.
        } while (true);
    }
private:
    WindowserverRenderer* rend;
};

//---- main ------------------------------------------------------------------

int main(int argc, char** argv) {
    (void) argc; (void) argv;

    //La ventana se crea aqui — wid disponible antes de terminal.initialize().
    WindowserverRenderer*     wsRenderer = new WindowserverRenderer(80, 60, 640, 400);
    ClientLocalTimerAdapter*  timerSvc   = new ClientLocalTimerAdapter(wsRenderer->getClient()->runtime());
    WindowserverInput*        input      = new WindowserverInput(wsRenderer);

    Terminal terminal;
    //initialize() registra blink (500ms) y flush (16ms) via timerSvc->addTimer()
    //→ LocalTimerService::addTimer() → pthread local. Cero round-trip al server.
    terminal.initialize(wsRenderer, input, timerSvc);
    //Dims + stride vienen del server via Surface — el terminal no asume nada
    //sobre barra de titulo ni bordes de la ventana.
    terminal.init(wsRenderer->surfaceWidth(),
                  wsRenderer->surfaceHeight(),
                  wsRenderer->surfaceStride());
    if (terminal.loadFont("a/system/fonts/terminus.fnt") != 0)
        terminal.loadFont("a/system/fonts/lucida.fnt");
    terminal.backgroundColor(0x00101828);
    terminal.setColor(0x00E0E0E0, 0x00101828);

    terminal.print("MKFREE TERMINAL v0.8\n");
    terminal.print("Launching shell...\n\n");

    int sv[2];
    if (socketpair(AF_LOCAL, SOCK_STREAM, 0, sv) < 0) {
        terminal.print("ERROR: socketpair fallo\n");
        while (1) msleep(1000);
    }
    g_shellFd = sv[0];

    char* args[] = { (char*) "console", 0 };
    int shellPid = execv_io("a/system/bin/shell.elf", args, sv[1], sv[1]);
    if (shellPid <= 0) {
        terminal.print("ERROR: execv_io fallo\n");
        while (1) msleep(1000);
    }

    terminal.beginLineEditor(0);

    pthread_t shellTid;
    pthread_create(&shellTid, 0, shellReaderThreadFn, &terminal);
    pthread_detach(shellTid);

    TerminalEvent ev;
    while (terminal.getInput()->pollEvent(&ev)) {
        switch (ev.type) {
            case TERM_EVENT_KEY_DOWN: terminal.feedChar(ev.keyboard.key); break;
            case TERM_EVENT_SPECIAL:  terminal.feedSpecial((SpecialKey) ev.special.keyId); break;
            case TERM_EVENT_CLOSE:    return 0;
            case TERM_EVENT_RESIZE:
                terminal.resize(ev.resize.width, ev.resize.height, ev.resize.stride);
                break;
            //Timers ya no llegan por aqui — corren en threads de CClient
            //y llaman a los callbacks directamente. Los casos residuales
            //quedan por completitud del enum.
            case TERM_EVENT_TIMER:
            case TERM_EVENT_KEY_UP:
            case TERM_EVENT_FOCUS:    break;
        }
    }
    return 0;
}
