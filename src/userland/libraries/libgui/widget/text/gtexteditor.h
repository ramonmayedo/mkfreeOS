#ifndef GTEXTEDITOR_H
#define GTEXTEDITOR_H
#include "../core/gcontrol.h"
#include "../../basics/cstring.h"
#include "../../basics/font.h"

class LocalTimerService;

//Motor base de edicion de texto. Implementa TODA la logica compartida:
//buffer estatico, cursor por offset, insert/erase, mouse-click-to-cursor,
//paint del texto + cursor, arrows/home/end/backspace/delete.
//
//Las subclases (GLineEdit, GTextBox, GRichEdit) solo ajustan comportamiento
//via hooks virtuales:
//   acceptsChar()  — filtrar chars invalidos (ej: GLineEdit rechaza '\n').
//   onEnterKey()   — que hacer con Enter: dispara callback o inserta '\n'.
//   moveCursorUp/Down — navegacion vertical (no-op en single-line).
//   hitTestToOffset / offsetToPixel — layout (single-line vs multi-line).
//
//Buffer estatico 2048 bytes por ahora. Migracion a gap buffer cuando
//GTextBox necesite mas capacidad.
class GTextEditor : public GControl {
public:
    GTextEditor(int x, int y, int w, int h);

    void        setText       (const char* t);
    const char* text          () const { return _buf; }
    void        setPlaceholder(const char* p);
    void        setFont       (Gfont* f);
    Gfont*      font          () const { return _font; }

    //Cursor
    int         cursorOffset() const { return _cursor; }
    void        setCursor   (int offset);

    //Seleccion (rango [selStart, selEnd) — -1/-1 = sin seleccion)
    void        select      (int start, int end);
    void        clearSelection();
    bool        hasSelection() const { return _selStart >= 0 && _selEnd > _selStart; }

    //Timer service opcional para el cursor blink. Si no se setea, el cursor
    //queda siempre visible mientras el widget tiene foco (feature igual queda
    //disponible, solo sin la animacion). Ownership: no owned — la app mantiene
    //vivo el service durante toda la vida del widget.
    void setTimerService(LocalTimerService* svc);

    //GControl/GWidget overrides
    bool  canFocus() const override { return true; }
    void  onPaint  (PaintContext& ctx) override;
    bool  onMouseDown(int x, int y)   override;
    bool  onMouseMove(int x, int y)   override;
    bool  onKeyEvent (unsigned int keycode, unsigned int modifiers,
                      unsigned int codepoint, bool pressed) override;
    void  onFocus() override;
    void  onBlur () override;

    //Hooks para subclases.
    virtual bool acceptsChar(unsigned int cp) {
        return cp >= 0x20 && cp <= 0xFF;   //Latin-1 imprimible por default
    }
    virtual bool onEnterKey() { return false; }   //return true = consumido
    virtual void moveCursorUp()   {}
    virtual void moveCursorDown() {}

protected:
    //Operaciones editables — utiles para subclases con acciones custom.
    void insertChar (unsigned int cp);
    void eraseRange (int from, int to);
    void moveCursor (int delta);
    void moveCursorHome();
    void moveCursorEnd();

    //Helpers de seleccion — usados por Shift+arrows y mouse drag. El anchor
    //es el extremo fijo mientras el `_cursor` se mueve; select() crea/actualiza
    //el rango entre anchor y cursor. Si `selecting=false`, se limpia el rango.
    void beginSelectionIfNone();
    void extendSelectionToCursor();
    void moveCursorWithSelect    (int delta, bool selecting);
    void moveCursorHomeWithSelect(bool selecting);
    void moveCursorEndWithSelect (bool selecting);

    //Boundaries de palabra. Word = run de [a-zA-Z0-9_] — puntuacion y
    //whitespace cuentan como separadores. Sin locale/UTF-8 awareness.
    int  nextWordRight(int from) const;
    int  nextWordLeft (int from) const;
    void moveCursorWordLeft (bool selecting);
    void moveCursorWordRight(bool selecting);

    //Navegacion vertical select-aware — llama moveCursorUp/Down (hooks
    //virtuales, no-op en single-line) y aplica el patron begin/extend
    //selection. Usado por KEY_UP/KEY_DOWN en el switch.
    void moveCursorVerticalWithSelect(int dir, bool selecting);

    //Clipboard — bindings de Ctrl+C/X/V. Usan root()->setClipboardText /
    //getClipboardText que a su vez baja a CClient (ownership model).
    void copyToClipboard();
    void cutToClipboard();
    void pasteFromClipboard();

    //Callback del timer de blink. Static — LocalTimerService::TimerFn es
    //void(*)(void*), no soporta metodos de instancia.
    static void blinkCallback(void* self);

    //Layout — subclases con multi-line los override.
    virtual int  hitTestToOffset(int x, int y);
    virtual void offsetToPixel  (int offset, int& outX, int& outY);

    //Hooks de paint. La base los tiene con impl single-line; las multi-line
    //(GTextBox) los override para iterar por lineas. El chrome (background,
    //border, cursor, placeholder, focoOutline) vive en onPaint del base y se
    //aplica igual a todas las subclases.
    virtual void paintText     (PaintContext& ctx);
    virtual void paintSelection(PaintContext& ctx);

    //Hook llamado tras cada setCursor(). Default no-op — solo GTextBox
    //override para reajustar _scrollY cuando el cursor sale del viewport.
    virtual void ensureCursorVisible() {}

    //Hooks para mantener metadata paralela al buffer (typico: spans de
    //estilo en GRichEdit). Default no-op — GTextBox/GLineEdit no usan.
    //Se invocan al final de insertChar/eraseRange antes de invalidate().
    virtual void onCharInserted(int offset)          { (void) offset; }
    virtual void onRangeErased (int from, int to)    { (void) from; (void) to; }

    static const int CAPACITY = 2048;

    char   _buf[CAPACITY];
    int    _length;
    int    _cursor;
    int    _selStart, _selEnd;
    //Anchor de la seleccion: extremo que queda fijo mientras el cursor se
    //mueve con Shift+arrows o mouse drag. -1 = sin anchor.
    int    _selAnchor;
    int    _scrollX, _scrollY;
    Gfont* _font;       //no owned
    string _placeholder;
    bool   _blinkOn;    //cursor visible este frame

    //Timer para el blink — id -1 = inactivo. LocalTimerService opcional
    //asignado por la app via setTimerService.
    LocalTimerService* _timerSvc;
    int                _blinkTimerId;
};

#endif
