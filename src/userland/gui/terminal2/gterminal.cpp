#include "gterminal.h"
#include <basics/canvasPainter.h>
#include <basics/gbitmap.h>
#include <basics/isurface.h>
#include <basics/templates.h>       //fastCopy (rep movsl)
#include <ClientObjects/LocalTimerService.h>
#include <interface/IClientRuntime.h>
#include <widget/window/gwindowwidget.h>   //_presentWindow->windowSurface()
#include <widget/core/paintcontext.h>
#include <input.h>   //KeyCode enum (KEY_UP/DOWN/LEFT/RIGHT)

//Adaptador ITimerService -> LocalTimerService con marshalling al main thread.
//
//Diseño UI-thread: el LocalTimerService dispara los callbacks en su propio
//pthread (uno por timer). Antes ejecutabamos el callback ahi directamente,
//lo que mutaba estado del engine + widget + surface desde threads workers
//→ carreras R1/R2/R3 con el main.
//
//Ahora: el LocalTimerService dispara `trampoline` en el timer thread; el
//trampoline solo hace `runtime->post(user_fn, user_arg)`. El main drena
//la cola en su proxima iteracion del event loop y ejecuta el user_fn
//(Terminal::toggleCursor / Terminal::flushDirty) en el UI thread.
//
//Resultado: la mutacion del bitmap y del surface corre siempre en main,
//serializada con onResize/onPaint por diseno (single thread), sin locks.
class ClientLocalTimerAdapter : public ITimerService {
public:
    struct Slot {
        TimerCallback   userFn;
        void*           userArg;
        IClientRuntime* runtime;
    };

    explicit ClientLocalTimerAdapter(IClientRuntime* rt)
        : _timers(rt), _runtime(rt), _slotCount(0) {}

    int addTimer(int intervalMs, TimerCallback cb, void* arg, bool periodic) override {
        if (_slotCount >= MAX_SLOTS) return -1;
        Slot* slot = &_slots[_slotCount++];
        slot->userFn  = cb;
        slot->userArg = arg;
        slot->runtime = _runtime;
        //LocalTimerService ejecuta `trampoline(slot)` en el timer thread.
        //trampoline postea (userFn, userArg) al main via runtime.
        return _timers.addTimer(intervalMs, &trampoline, slot, periodic);
    }
    void cancelTimer(int id) override { _timers.cancelTimer(id); }

private:
    static void trampoline(void* p) {
        Slot* s = (Slot*) p;
        if (s && s->runtime && s->userFn)
            s->runtime->post((void (*)(void*)) s->userFn, s->userArg);
    }

    static const int  MAX_SLOTS = 8;
    LocalTimerService _timers;
    IClientRuntime*   _runtime;
    Slot              _slots[MAX_SLOTS];
    int               _slotCount;
};

GTerminal::GTerminal(int x, int y, int w, int h, IClientRuntime* runtime)
    : GWidget(x, y, w, h), _bitmap(0), _pendingBitmap(0), _timerSvc(0),
      _presentWindow(0), _syncCb(0) {
    _bitmap   = new GgraphicsBitmap(w, h);
    _timerSvc = new ClientLocalTimerAdapter(runtime);
}

GTerminal::~GTerminal() {
    delete _timerSvc;
    delete _bitmap;
}

void GTerminal::bootEngine(const char* fontPath, int fg, int bg) {
    //initialize registra r/i/t. Nosotros somos r Y i (i es stub).
    _term.initialize(this, this, _timerSvc);
    //stride = width del bitmap — layout tightly-packed.
    _term.init(_bounds.width(), _bounds.height(), _bitmap->width());
    if (_term.loadFont(fontPath) != 0)
        _term.loadFont("a/system/fonts/lucida.fnt");
    _term.backgroundColor(bg);
    _term.setColor(fg, bg);
}

//ITerminalRenderer::initialize — el motor pide el buffer. Se lo damos.
//Durante onResize devolvemos el _pendingBitmap (el nuevo, aún no publicado
//como _bitmap) para que el renderer se enlace al buffer correcto. Fuera
//del resize path, _pendingBitmap==0 y devolvemos el activo.
int* GTerminal::initialize(int w, int h) {
    (void) w; (void) h;   //ya conocemos el tamano del bitmap
    GgraphicsBitmap* target = _pendingBitmap ? _pendingBitmap : _bitmap;
    return target->getGraphicsBitmap();
}

//ITerminalRenderer::flush — el motor termino un frame. Preferimos blit
//directo al surface del window + present: el timer del blink/flush corre
//en un pthread propio y no puede depender del event loop del window para
//repintar (recvServerMsg bloquea). Fallback: invalidate por si no hay
//window configurado.
//
//Importante: obtenemos el surface del window en cada llamada (no cache) —
//tras un EVENT_RESIZE_REQUEST el server nos da un buffer nuevo y el viejo se
//destruye. Cachear el ISurface previo causaba #PF-KILL (dangling pointer).
void GTerminal::flush(int x, int y, int w, int h) {
    if (!_presentWindow || !_bitmap) {
        invalidate(Grect(x, y, w, h));
        return;
    }
    //Bajo lock del window: si main thread está en handleResize borrando el
    //surface previo, tiene que esperar; y viceversa (R1). El lock es
    //del window, no de GTerminal, porque handleResize vive en GWindowWidget.
    _presentWindow->lockSurface();
    ISurface* s = _presentWindow->windowSurface();
    if (!s) {
        _presentWindow->unlockSurface();
        invalidate(Grect(x, y, w, h));
        return;
    }
    int* src   = _bitmap->getGraphicsBitmap();
    int  sw    = _bitmap->width();
    int  wx0   = _bounds.x() + x;   //offset del widget en el window
    int  wy0   = _bounds.y() + y;
    int* dst   = (int*) s->data();
    int  dstr  = s->stride();
    //Copia por fila con rep movsl — mismo patron que canvasPainter::drawBitmap.
    for (int i = 0; i < h; i++) {
        int* srow = src + (y + i) * sw + x;
        int* drow = dst + (wy0 + i) * dstr + wx0;
        fastCopy((u32*) drow, (u32*) srow, (u32) w);
    }
    Grect r(wx0, wy0, w, h);
    s->invalidate(r);
    s->present();
    _presentWindow->unlockSurface();
}

void GTerminal::onPaint(PaintContext& ctx) {
    if (!ctx.canvas || !_bitmap) return;
    //Blit del bitmap del terminal al canvas del widget. ctx.widgetRect es
    //(0,0,w,h) — la posicion global la aporta canvas->pointRect.
    ctx.canvas->drawBitmap(_bitmap, ctx.widgetRect, 0, 0);
}

void GTerminal::onResize() {
    int w = _bounds.width();
    int h = _bounds.height();
    if (w <= 0 || h <= 0) return;
    //Técnica pending-bitmap: no borrar _bitmap hasta que el motor haya
    //publicado el ptr al nuevo. Sin esto, entre `delete _bitmap` y
    //`_term.resize`, el timer thread del engine podía escribir al
    //_renderer->_buffer que apuntaba al bitmap ya liberado (R2).
    //
    //Orden:
    //  1. Alocar _pendingBitmap (nuevo).
    //  2. _term.resize toma Terminal::_mutex — timer no puede correr.
    //     Adentro llama a initialize() → devuelve _pendingBitmap->
    //     getGraphicsBitmap() (por eso initialize prefiere _pendingBitmap
    //     cuando existe). El renderer._buffer queda actualizado al nuevo.
    //  3. Publicar: _bitmap = _pendingBitmap. Pointer write x86 = atómico
    //     y el timer sólo lee _bitmap dentro de flush(), que ya está bajo
    //     surfaceMutex del window (no concurrente con este swap).
    //  4. Borrar el oldBitmap: nadie lo referencia más (renderer._buffer
    //     apunta al nuevo, _bitmap también).
    _pendingBitmap = new GgraphicsBitmap(w, h);
    _term.resize(w, h, _pendingBitmap->width());
    //Swap + delete SÓLO cuando ningún flush del timer esté ejecutando: usamos
    //el mismo lock del window que ya toma flush(). Si el timer está mid-blit
    //con `src = _bitmap->getGraphicsBitmap()` cacheado del viejo, tiene que
    //terminar antes del delete — sin esto, use-after-free (R2).
    GgraphicsBitmap* oldBitmap = 0;
    if (_presentWindow) _presentWindow->lockSurface();
    oldBitmap = _bitmap;
    _bitmap = _pendingBitmap;
    _pendingBitmap = 0;
    if (_presentWindow) _presentWindow->unlockSurface();
    delete oldBitmap;
}

bool GTerminal::onKeyEvent(unsigned int kc, unsigned int mods,
                           unsigned int cp, bool pressed) {
    (void) mods;
    if (!pressed) return true;   //release: nada que hacer aqui
    //Tecla fisica de navegacion -> API SpecialKey (sin colision con texto).
    switch (kc) {
        case KEY_UP:    _term.feedSpecial(SK_UP);    if (_syncCb) _syncCb(); return true;
        case KEY_DOWN:  _term.feedSpecial(SK_DOWN);  if (_syncCb) _syncCb(); return true;
        case KEY_LEFT:  _term.feedSpecial(SK_LEFT);  if (_syncCb) _syncCb(); return true;
        case KEY_RIGHT: _term.feedSpecial(SK_RIGHT); if (_syncCb) _syncCb(); return true;
        default: break;
    }
    //Cualquier otra tecla: si trae codepoint valido, va como caracter.
    if (cp == 0xFFFFFFFFu) return true;
    if (cp > 0xFF) cp = '?';                //font solo cubre Latin-1
    _term.feedChar((int) cp);
    if (_syncCb) _syncCb();
    return true;
}

bool GTerminal::onMouseDown(int x, int y) {
    (void) x; (void) y;
    requestFocus();
    return true;
}

bool GTerminal::onMouseWheel(int delta) {
    //delta positivo = usuario scrollea hacia arriba (mostrar historia).
    //Mover viewportTop hacia atras. setViewportTop clampea; syncCb refresca
    //el thumb del scrollbar externo.
    const int STEP = 3;   //3 lineas por notch
    int cur = _term.getViewportTop();
    _term.setViewportTop(cur - delta * STEP);
    if (_syncCb) _syncCb();
    return true;
}
