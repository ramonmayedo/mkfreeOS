#ifndef GTERMINAL_H
#define GTERMINAL_H
#include <widget/core/gwidget.h>
#include "../../system/terminal/terminal.h"   //Terminal, ITerminalRenderer, ITerminalInput

class GgraphicsBitmap;
class ITimerService;
class ISurface;
class GWindowWidget;
class IClientRuntime;

//Widget que aloja el motor Terminal (userland/terminal) pintando sobre
//un lienzo propio (GgraphicsBitmap). onPaint del widget blit ese lienzo
//al canvas del widget tree.
//
//El motor recibe input via `feedKey` — llamado desde onKeyDown del widget,
//sin usar el ITerminalInput::pollEvent (evita necesidad de un pthread lector
//que compita con el event loop del window). El ITerminalInput se pasa por
//completitud del contrato — es un stub que nadie invoca.
//
//La app owna el fd del shell (g_shellFd) y el thread lector como en el
//terminal_w actual: read(fd) -> terminal.print() actualiza el bitmap y
//llama flush() -> widget.invalidate().
class GTerminal : public GWidget,
                  public ITerminalRenderer,
                  public ITerminalInput {
public:
    GTerminal(int x, int y, int w, int h, IClientRuntime* runtime);
    ~GTerminal() override;

    //Init del motor. Hay que llamarlo despues de que el widget este pintado
    //al menos una vez (para tener bitmap listo) o antes con dims fijos —
    //aqui es antes: creamos el bitmap en ctor, el motor lo consume aqui.
    //fontPath: ruta al .fnt (ej. "a/kernel/uses/terminus.fnt").
    void bootEngine(const char* fontPath, int fg, int bg);

    //Acceso al motor para que main.cc haga print/beginLineEditor/etc.
    Terminal* engine() { return &_term; }

    //Bypass del event loop del widget tree: cuando el motor termina un
    //frame (blink del cursor, output nuevo), presentamos directo al
    //surface del window sin esperar a `window.run()`. Sin esto el blink
    //se ve muy lento — se aplicaria solo cuando llega otro event del server.
    //
    //Guardamos el GWindowWidget (no el surface directo) porque el server
    //puede reemplazar el surface interno tras un EVENT_RESIZE_REQUEST — cachear
    //el ISurface causaria un dangling pointer (bug historico #PF-KILL).
    void setPresentWindow(GWindowWidget* w) { _presentWindow = w; }

    //Callback opcional: la app lo instala para reajustar el scrollbar tras
    //cada key del usuario. Corre en el main thread (thread-safe respecto al
    //widget tree). El flush timer del motor NO lo dispara — sync tras key.
    typedef void (*SyncCb)();
    void setSyncCb(SyncCb cb) { _syncCb = cb; }

    //ITerminalRenderer
    int* initialize(int w, int h) override;
    void flush(int x, int y, int w, int h) override;

    //ITerminalInput — stub. El motor no lo consume (usamos feedKey directo).
    bool pollEvent(TerminalEvent* ev) override { (void) ev; return false; }

    //Overrides GWidget
    void onPaint     (PaintContext& ctx) override;
    void onResize    ()                  override;
    //Rich key handler — traduce arrows fisicas al opcode del LineEditor
    //(0x25-0x28) y pasa caracteres normales al motor.
    bool onKeyEvent  (unsigned int keycode, unsigned int modifiers,
                      unsigned int codepoint, bool pressed) override;
    bool onMouseDown (int x, int y)      override;
    bool onMouseWheel(int delta)         override;
    bool canFocus    () const override           { return true; }

private:
    GgraphicsBitmap* _bitmap;        //lienzo donde pinta el motor
    //Bitmap "pendiente" durante onResize: se aloca, se hace _term.resize
    //(que llama a initialize() y publica el ptr al renderer), y sólo
    //DESPUÉS se hace el swap _bitmap = _pendingBitmap + delete oldBitmap.
    //Sin esto: entre delete _bitmap y _term.resize, el renderer._buffer
    //apunta a heap liberado y el timer thread puede escribir en él (R2).
    GgraphicsBitmap* _pendingBitmap;
    Terminal         _term;          //motor de terminal
    ITimerService*   _timerSvc;      //adapter local (ClientLocalTimerAdapter en cpp)
    GWindowWidget*   _presentWindow; //window para obtener surface fresh en cada flush
    SyncCb           _syncCb;        //hook post-key para sync del scrollbar (opcional)
};

#endif
