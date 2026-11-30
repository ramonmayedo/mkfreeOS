//terminal2 — terminal windowed reconstruido sobre el widget tree.
//Layout: GWindowWidget host + GTerminal (motor Terminal) a la izquierda +
//GScrollBar cableado a la derecha. El motor sigue siendo el mismo de
//userland/terminal — el widget solo le da un lienzo (GgraphicsBitmap) y
//le rutea keys via feedKey.

#include "gterminal.h"
#include <GClient/GClient.h>
#include <widget/window/gwindowwidget.h>
#include <widget/scrollbar/gscrollbar.h>
#include <interface/IClientRuntime.h>     //post() para marshalear al UI thread
#include "../../system/terminal/terminal.h"   //extern g_shellFd, shellReaderThreadFn
#include <unistd.h>
#include <pthread.h>
#include <memory.h>                       //memcpy (libc del proyecto)
#include <sys/socket.h>

//Simbolo global requerido por CWindow::flush() / flushRect() (protocolo cliente).
CClient* application = 0;

//Refs globales para los callbacks C-style del scrollbar y del sync post-key.
//Un solo terminal + un solo scrollbar por proceso — sin ambiguedad.
static GTerminal*  g_term = 0;
static GScrollBar* g_sb   = 0;

//El usuario movio el thumb del scrollbar — mover el viewport del motor.
static void onScrollValueChanged(IWidget*) {
    if (g_term && g_sb) g_term->engine()->setViewportTop(g_sb->value());
}

//Sync scrollbar desde el estado actual del motor. Llamado tras bootEngine
//(dims iniciales) y desde GTerminal::onKeyDown (via setSyncCb) para reflejar
//cambios en total/viewport cuando el buffer crece.
static void syncScrollbar() {
    if (!g_term || !g_sb) return;
    int total   = g_term->engine()->getTotalRows();
    int visible = g_term->engine()->getRows();
    int maxTop  = total > visible ? total - visible : 0;
    g_sb->setMaximum (maxTop);
    g_sb->setPageSize(visible);
    g_sb->setValue   (g_term->engine()->getViewportTop());
}

//Server cambio dims (maximize / restore / resize interactivo) -> WidgetRoot
//adopta el nuevo clientRect via setBounds y dispara su callback `resized`.
//Aqui reajustamos los hijos: terminal ocupa el area menos SB_W a la derecha;
//scrollbar dockeada al lado derecho. GTerminal::onResize recrea su bitmap y
//avisa al motor Terminal via Terminal::resize.
static const int SB_W = 14;

static void onRootResized(IWidget* sender) {
    if (!g_term || !g_sb || !sender) return;
    Grect cr = sender->bounds();
    g_term->setBounds(Grect(0, 0, cr.width() - SB_W, cr.height()));
    g_sb  ->setBounds(Grect(cr.width() - SB_W, 0, SB_W, cr.height()));
    syncScrollbar();   //dims del motor cambiaron -> refrescar thumb
}

//---- Shell reader marshaleado al UI thread ---------------------------------
//El shell reader vive en un pthread propio (bloquea en read()). Antes
//llamaba terminal.putChar() directamente desde ese thread → mutación
//cross-thread del engine + bitmap. Ahora empaqueta cada chunk en un
//PrintTask y lo postea al main via runtime->post; el main lo ejecuta
//en su próxima iteración del event loop.
struct PrintTask { Terminal* engine; int len; char data[1]; };  //flexible tail

static void printTaskFn(void* p) {
    PrintTask* pt = (PrintTask*) p;
    for (int i = 0; i < pt->len; i++) pt->engine->putChar(pt->data[i]);
    delete[] (char*) pt;   //alocado como char[] mas abajo
}

struct ShellReaderCtx { Terminal* engine; IClientRuntime* runtime; };

static void* shellReaderMarshaled(void* arg) {
    ShellReaderCtx* ctx = (ShellReaderCtx*) arg;
    while (true) {
        char buf[64];
        int n = read(g_shellFd, buf, sizeof(buf));
        if (n <= 0) { msleep(50); continue; }
        //Alocar como char[] contiguo para task + payload (flexible array).
        char* raw = new char[sizeof(PrintTask) + n];
        PrintTask* pt = (PrintTask*) raw;
        pt->engine = ctx->engine;
        pt->len    = n;
        memcpy(pt->data, buf, n);
        ctx->runtime->post(&printTaskFn, pt);
    }
    return 0;
}

int main(int argc, char** argv) {
    (void) argc; (void) argv;

    GClient client;
    application = &client;

    GWindowWidget window(80, 60, 640, 400);
    window.setTitle("terminal2");
    window.setIconPath("a/cons.png");

    //SB_W declarada arriba (compartida con onRootResized).
    const int W    = 640;
    const int H    = 400;

    GTerminal* term = new GTerminal(0, 0, W - SB_W, H, client.runtime());
    g_term = term;

    GScrollBar* sb = new GScrollBar(W - SB_W, 0, SB_W, H,
                                     GScrollBar::Vertical);
    g_sb = sb;
    sb->setMinimum(0);
    sb->setMaximum(0);        //resincronizado tras bootEngine
    sb->setPageSize(1);
    sb->valueChanged = &onScrollValueChanged;

    window.addChild(term);
    window.addChild(sb);

    //Double buffer client-side: handleResize omite el pre-fill gris del
    //SHM cuando _doubleBuffer=true y el server sólo ve rects completos
    //vía BufferedSurface::present() (memcpy bulk local→SHM). Sin esto,
    //el fondo oscuro del terminal deja ver el gris del tema entre el
    //pre-fill y el repaintDirty durante resize interactivo → parpadeo.
    //Debe llamarse ANTES de attach() para envolver el WindowSurface inicial.
    //window.setDoubleBuffer(true);

    window.attach(&client);
    window.show();

    //Hook: server cambia dims (maximize/restore/resize) -> reajustar hijos.
    //setBounds dispara onResize en term/sb; GTerminal::onResize recrea
    //bitmap + Terminal::resize.
    window.root()->resized = &onRootResized;

    //Focus inicial al terminal para que las teclas lleguen al widget sin
    //necesidad de un primer click.
    term->requestFocus();

    //Bypass del event loop para el blink/flush timer del motor: darle al
    //widget el window para blit directo desde su thread. Pasamos el window
    //(no el surface) porque el server puede reemplazar el surface tras
    //resize — obtener fresh en cada flush evita el dangling pointer.
    term->setPresentWindow(&window);

    //Bootear el motor DESPUES de attach — ya hay pipeline listo si el motor
    //quiere hacer flush inmediato en algun setup interno.
    term->bootEngine("a/system/fonts/terminus.fnt", 0x00E0E0E0, 0x00101828);

    //Sync post-init + hook para resync tras cada key.
    syncScrollbar();
    term->setSyncCb(&syncScrollbar);

    term->engine()->print("MKFREE TERMINAL v0.8 (widget)\n");
    term->engine()->print("Launching shell...\n\n");
    syncScrollbar();   //los prints iniciales tambien mueven el buffer

    //Shell — patron identico al terminal_w:
    //  socketpair -> g_shellFd = sv[0]; execv_io("shell.elf",...,sv[1],sv[1])
    //  -> pthread lector que read(sv[0]) y llama terminal.print().
    int sv[2];
    if (socketpair(AF_LOCAL, SOCK_STREAM, 0, sv) < 0) {
        term->engine()->print("ERROR: socketpair fallo\n");
        window.run();
        return 1;
    }
    g_shellFd = sv[0];

    char* args[] = { (char*) "console", 0 };
    int shellPid = execv_io("a/system/bin/shell.elf", args, sv[1], sv[1]);
    if (shellPid <= 0) {
        term->engine()->print("ERROR: execv_io fallo\n");
        window.run();
        return 1;
    }

    //LineEditor comienza vacio (sin prompt propio — el shell lo emite).
    term->engine()->beginLineEditor(0);

    //Shell reader marshaleado al UI thread: reader pthread lee chunks del
    //shell y los postea al main via runtime.post. El main los ejecuta
    //(putChar por char) en el UI thread → sin race con onResize/onPaint.
    static ShellReaderCtx readerCtx;   //static: la vida = duracion del proceso
    readerCtx.engine  = term->engine();
    readerCtx.runtime = client.runtime();
    pthread_t shellTid;
    pthread_create(&shellTid, 0, shellReaderMarshaled, &readerCtx);
    pthread_detach(shellTid);

    //Loop de eventos del widget tree — drena mensajes del server y
    //rutea keys/mouse a los widgets. GTerminal::onKeyDown reenvia al motor
    //y dispara syncScrollbar via setSyncCb.
    window.run();
    return 0;
}
