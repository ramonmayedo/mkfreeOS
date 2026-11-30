#ifndef TERMINAL_H
#define TERMINAL_H
#include <pthread.h>
#include <text/textgrid.h>

struct FontHeader {
    unsigned int  typeFile;
    unsigned char magic[6];
    unsigned int  family;
    unsigned char width;
    unsigned char height;
    unsigned int  countChar;
    char          name[128];
};

typedef void (*TimerCallback)(void*);

//Contrato del servicio de timers. El motor de terminal registra sus tareas
//periodicas (blink 500ms, flush 16ms) sin conocer si el pump es un pthread
//propio, el loop del windowserver, o un timer del kernel.
class ITimerService {
public:
    virtual ~ITimerService() {}
    virtual int  addTimer   (int intervalMs, TimerCallback cb, void* arg, bool periodic) = 0;
    virtual void cancelTimer(int id) = 0;
};

//SpecialKey — teclas fisicas de navegacion/edicion que NO tienen codepoint.
//Separadas del stream de texto siguiendo el patron Win32/Cocoa/DOM (dos vias
//distintas para "caracter" vs "tecla especial") — evita colisiones entre
//codepoints imprimibles (%,&,') y opcodes de arrow.
enum SpecialKey {
    SK_LEFT,
    SK_UP,
    SK_RIGHT,
    SK_DOWN,
    SK_HOME,
    SK_END,
    SK_PAGE_UP,
    SK_PAGE_DOWN,
    SK_DELETE,
    SK_INSERT,
};

enum TerminalEventType {
    TERM_EVENT_KEY_DOWN,    //keyboard.key = codepoint imprimible o control ASCII
    TERM_EVENT_KEY_UP,
    TERM_EVENT_SPECIAL,     //special.keyId = SpecialKey (navegacion/edicion)
    TERM_EVENT_RESIZE,
    TERM_EVENT_CLOSE,
    TERM_EVENT_FOCUS,
    TERM_EVENT_TIMER
};

struct TerminalEvent {
    TerminalEventType type;
    union {
        struct { int key; int modifiers;             } keyboard;   //char event
        struct { int keyId; int modifiers;           } special;    //SpecialKey event
        struct { int width; int height; int stride;  } resize;
        struct { int timerId;                        } timer;
    };
};

//Contrato de entrada. `pollEvent` es BLOQUEANTE — devuelve true cuando llega
//un evento, false si la fuente cerro (main loop debe terminar).
class ITerminalInput {
public:
    virtual ~ITerminalInput() {}
    virtual bool pollEvent(TerminalEvent* ev) = 0;
};

//Contrato que aisla al motor de terminal del backend de dibujo.
class ITerminalRenderer {
public:
    virtual ~ITerminalRenderer() {}
    virtual int* initialize(int width, int height) = 0;
    virtual void flush(int x, int y, int w, int h) = 0;
    virtual bool scroll(int x, int y, int w, int h, int shiftPixels) {
        (void) x; (void) y; (void) w; (void) h; (void) shiftPixels;
        return false;
    }
};

class LineEditor;
class AnsiParser;
class TextViewport;
class TextCursor;
class TerminalRenderer;
class TerminalAnsiTarget;   //interno al engine, adapter para AnsiParser

//Fachada: orquesta parser + buffer + view + renderer. Owns el mutex global.
//API publica sin cambios respecto a la implementacion monolitica anterior —
//los callers (terminal.cc standalone, terminal_w/main.cc windowed) no ven la
//refactorizacion.
class Terminal {
public:
    Terminal();
    ~Terminal();

    void initialize(ITerminalRenderer* r, ITerminalInput* i, ITimerService* t);
    int  init(int width, int height, int stride = -1);
    void resize(int newWidth, int newHeight, int newStride);
    //Fuerza repaint completo desde el estado logico.
    void redraw();
    void backgroundColor(int color);

    int  loadFont(const char* path);
    void drawChar(int col, int row, char ch, int fg, int bg);
    void drawText(int col, int row, const char* s, int fg, int bg);

    void setCursor(int col, int row);
    void toggleCursor();
    void flushDirty();
    void hideCursor();

    void setColor(int fg, int bg);
    void putChar(char c);
    void print(const char* s);
    void clear();

    //API dual: separa flujo de texto de eventos de tecla especial.
    //Patron estandar Win32/Cocoa/DOM — cero colisiones entre codepoints y
    //opcodes de navegacion.
    void feedChar   (int cp);            //imprimible + control ASCII (Enter/Bksp/Tab)
    void feedSpecial(SpecialKey k);      //flechas, HOME/END, PageUp/Down, ...
    ITerminalInput* getInput() { return _input; }
    void beginLineEditor(const char* prompt);

    int  getCols() const;
    int  getRows() const;
    int  getCursorCol();
    int  getCursorRow();

    //Viewport / scrollback — accesores publicos para clientes que quieren
    //cablear un scrollbar. offsetRow es la fila absoluta que aparece al top
    //del viewport visible. totalRows es el numero de filas del grid entero
    //(includes historia).
    int  getViewportTop() const;
    int  getTotalRows()   const;
    void setViewportTop(int absRow);

private:
    ITerminalRenderer* _backend;
    ITerminalInput*    _input;
    ITimerService*     _timer;
    int  _blinkTimerId, _flushTimerId;
    LineEditor* _editor;
    pthread_mutex_t _mutex;

    TextGrid*           _grid;
    TextViewport*       _viewport;
    TextCursor*         _cursor;
    AnsiParser*         _parser;
    TerminalAnsiTarget* _target;
    TerminalRenderer*   _renderer;

    int  _defaultFg, _defaultBg;    //preserved para lazy setup pre-init()
};

//fd del extremo del socketpair que queda con el terminal.
//-1 = sin shell (modo standalone: LineEditor imprime su propio prompt).
extern int g_shellFd;
void* shellReaderThreadFn(void* arg);

#endif
