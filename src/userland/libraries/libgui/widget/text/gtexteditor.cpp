#include "gtexteditor.h"
#include "../../basics/canvasPainter.h"
#include "../core/theme.h"
#include "../core/paintcontext.h"
#include <ClientObjects/LocalTimerService.h>
#include "../../../libc/includes/input.h"

//Impl del motor de edicion. Ver header para el contrato y la jerarquia.
//Layout monoespaciada:
//   pos_x(offset) = padding + offset * (font.width + font.spaceSeparator)
//La geometria multi-line vive en offsetToPixel/hitTestToOffset — override
//en GTextBox cuando exista. Aca solo single-line horizontal.

GTextEditor::GTextEditor(int x, int y, int w, int h)
    : GControl(x, y, w, h),
      _length(0),
      _cursor(0),
      _selStart(-1), _selEnd(-1),
      _selAnchor(-1),
      _scrollX(0), _scrollY(0),
      _font(0),
      _placeholder(""),
      _blinkOn(true),
      _timerSvc(0),
      _blinkTimerId(-1) {
    _buf[0] = 0;
}

void GTextEditor::setTimerService(LocalTimerService* svc) {
    _timerSvc = svc;
}

void GTextEditor::setText(const char* t) {
    _length = 0;
    if (t) {
        while (t[_length] && _length < CAPACITY - 1) {
            _buf[_length] = t[_length];
            _length++;
        }
    }
    _buf[_length] = 0;
    _cursor = _length;
    clearSelection();
    ensureCursorVisible();
    invalidate();
}

void GTextEditor::setPlaceholder(const char* p) {
    _placeholder = p ? p : "";
    invalidate();
}

void GTextEditor::setFont(Gfont* f) {
    _font = f;
    invalidate();
}

void GTextEditor::setCursor(int offset) {
    if (offset < 0) offset = 0;
    if (offset > _length) offset = _length;
    _cursor = offset;
    ensureCursorVisible();   //no-op en single-line; GTextBox lo usa para scroll
    invalidate();
}

void GTextEditor::select(int start, int end) {
    if (start < 0) start = 0;
    if (end > _length) end = _length;
    if (start > end) { int t = start; start = end; end = t; }
    _selStart = start;
    _selEnd   = end;
    invalidate();
}

void GTextEditor::clearSelection() {
    _selStart = _selEnd = -1;
}

//----- edicion ---------------------------------------------------------------
//Todas las mutaciones pasan por insertChar/eraseRange — subclases custom
//pueden interceptarlas antes o despues sin duplicar aritmetica del buffer.

void GTextEditor::insertChar(unsigned int cp) {
    if (_length >= CAPACITY - 1) return;
    if (cp > 0xFF) return;  //Latin-1 por ahora — sin UTF-8 encode
    //Shift derecha desde cursor.
    for (int i = _length; i > _cursor; i--) _buf[i] = _buf[i - 1];
    _buf[_cursor] = (char) cp;
    int insertedOffset = _cursor;
    _length++;
    _cursor++;
    _buf[_length] = 0;
    clearSelection();
    onCharInserted(insertedOffset);   //subclases (GRichEdit) desplazan spans
    //_cursor mutado directo — no pasa por setCursor(). Llamar explicito el hook
    //para que subclases con scroll (GTextBox) reajusten _scrollY al tipear.
    ensureCursorVisible();
    invalidate();
}

void GTextEditor::eraseRange(int from, int to) {
    if (from < 0) from = 0;
    if (to > _length) to = _length;
    if (from >= to) return;
    int n = to - from;
    for (int i = from; i + n <= _length; i++) _buf[i] = _buf[i + n];
    _length -= n;
    if (_cursor > to)      _cursor -= n;
    else if (_cursor > from) _cursor = from;
    _buf[_length] = 0;
    clearSelection();
    onRangeErased(from, to);   //subclases (GRichEdit) desplazan/clip spans
    ensureCursorVisible();
    invalidate();
}

void GTextEditor::moveCursor(int delta) {
    setCursor(_cursor + delta);
}

void GTextEditor::moveCursorHome() { setCursor(0); }
void GTextEditor::moveCursorEnd () { setCursor(_length); }

//----- helpers de seleccion --------------------------------------------------
//Modelo estandar de editor: hay un `anchor` (extremo fijo) y el `cursor` se
//mueve. select(anchor, cursor) reordena automaticamente si van al reves.

void GTextEditor::beginSelectionIfNone() {
    if (_selAnchor < 0) _selAnchor = _cursor;
}

void GTextEditor::extendSelectionToCursor() {
    if (_selAnchor < 0) return;
    if (_selAnchor == _cursor) { clearSelection(); return; }
    select(_selAnchor, _cursor);
}

void GTextEditor::moveCursorWithSelect(int delta, bool selecting) {
    if (selecting) beginSelectionIfNone();
    else         { clearSelection(); _selAnchor = -1; }
    setCursor(_cursor + delta);
    if (selecting) extendSelectionToCursor();
}

void GTextEditor::moveCursorHomeWithSelect(bool selecting) {
    if (selecting) beginSelectionIfNone();
    else         { clearSelection(); _selAnchor = -1; }
    setCursor(0);
    if (selecting) extendSelectionToCursor();
}

void GTextEditor::moveCursorEndWithSelect(bool selecting) {
    if (selecting) beginSelectionIfNone();
    else         { clearSelection(); _selAnchor = -1; }
    setCursor(_length);
    if (selecting) extendSelectionToCursor();
}

void GTextEditor::moveCursorVerticalWithSelect(int dir, bool selecting) {
    if (selecting) beginSelectionIfNone();
    else         { clearSelection(); _selAnchor = -1; }
    if (dir < 0) moveCursorUp();   //no-op en single-line
    else         moveCursorDown();
    if (selecting) extendSelectionToCursor();
}

//----- clipboard -------------------------------------------------------------

void GTextEditor::copyToClipboard() {
    if (!hasSelection()) return;
    IWidget* r = root();
    if (!r) return;
    r->setClipboardText(_buf + _selStart, _selEnd - _selStart);
}

void GTextEditor::cutToClipboard() {
    if (!hasSelection()) return;
    copyToClipboard();
    eraseRange(_selStart, _selEnd);
    _selAnchor = -1;
}

void GTextEditor::pasteFromClipboard() {
    IWidget* r = root();
    if (!r) return;
    //Buffer temp acotado — CAPACITY-1 asegura NUL terminator si alguien
    //quisiera leer despues. Paste > CAPACITY se trunca (MVP).
    char buf[CAPACITY];
    int n = r->getClipboardText(buf, CAPACITY - 1);
    if (n <= 0) return;
    if (n > CAPACITY - 1) n = CAPACITY - 1;
    if (hasSelection()) eraseRange(_selStart, _selEnd);
    //Insertar char por char — respeta acceptsChar (GLineEdit filtra \n) y
    //mantiene los invariantes de spans via onCharInserted (GRichEdit).
    for (int i = 0; i < n; i++) {
        insertChar((unsigned int) (unsigned char) buf[i]);
    }
    _selAnchor = -1;
}

//----- word-jump (Ctrl+arrows) -----------------------------------------------

static bool isWordChar(char c) {
    return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z')
        || (c >= '0' && c <= '9') || c == '_';
}

int GTextEditor::nextWordRight(int from) const {
    int i = from;
    //Si estamos dentro de una palabra, saltar al final de la palabra.
    while (i < _length &&  isWordChar(_buf[i])) i++;
    //Despues saltar el whitespace/puntuacion hasta el inicio de la
    //siguiente palabra (o EOF).
    while (i < _length && !isWordChar(_buf[i])) i++;
    return i;
}

int GTextEditor::nextWordLeft(int from) const {
    int i = from;
    //Simetrico: saltar whitespace a la izquierda, despues word chars.
    while (i > 0 && !isWordChar(_buf[i - 1])) i--;
    while (i > 0 &&  isWordChar(_buf[i - 1])) i--;
    return i;
}

void GTextEditor::moveCursorWordLeft(bool selecting) {
    if (selecting) beginSelectionIfNone();
    else         { clearSelection(); _selAnchor = -1; }
    setCursor(nextWordLeft(_cursor));
    if (selecting) extendSelectionToCursor();
}

void GTextEditor::moveCursorWordRight(bool selecting) {
    if (selecting) beginSelectionIfNone();
    else         { clearSelection(); _selAnchor = -1; }
    setCursor(nextWordRight(_cursor));
    if (selecting) extendSelectionToCursor();
}

//----- layout single-line ----------------------------------------------------

int GTextEditor::hitTestToOffset(int x, int y) {
    (void) y;   //single-line ignora Y
    if (!_font) return _cursor;
    int step = _font->width + _font->spaceSeparator;
    if (step <= 0) step = 1;
    //Padding hardcoded a 4 — matchea el default de Theme::textEditor.padding.
    //Onchange: si algun app override el theme con otro padding, el hitTest
    //queda ligeramente desalineado (tolerable — el usuario click a media letra
    //igual selecciona el offset correcto casi siempre).
    int padding = 4;
    int px = x - padding + _scrollX;
    if (px < 0) return 0;
    int offset = px / step;
    if (offset > _length) offset = _length;
    return offset;
}

void GTextEditor::offsetToPixel(int offset, int& outX, int& outY) {
    if (!_font) { outX = 0; outY = 0; return; }
    int step = _font->width + _font->spaceSeparator;
    int padding = 4;
    outX = padding + offset * step - _scrollX;
    outY = padding - _scrollY;
}

//----- foco + blink -----------------------------------------------------------
//blinkCallback corre en el thread del timer (LocalTimerService = pthread por
//timer). Solo muta `_blinkOn` (word-write atomico) y llama invalidate().
//Mismo patron que terminal_engine.cpp — la app single-thread del notepad no
//tiene races. Si en el futuro alguien muta el buffer desde otro thread hay
//que meter un mutex.

void GTextEditor::blinkCallback(void* self) {
    GTextEditor* e = (GTextEditor*) self;
    e->_blinkOn = !e->_blinkOn;
    e->invalidate();
}

void GTextEditor::onFocus() {
    _blinkOn = true;
    if (_timerSvc && _blinkTimerId < 0)
        _blinkTimerId = _timerSvc->addTimer(500, blinkCallback, this, true);
    invalidate();
}

void GTextEditor::onBlur() {
    if (_timerSvc && _blinkTimerId >= 0) {
        _timerSvc->cancelTimer(_blinkTimerId);
        _blinkTimerId = -1;
    }
    _blinkOn = true;    //proximo focus arranca visible
    invalidate();
}

//----- mouse ------------------------------------------------------------------

bool GTextEditor::onMouseDown(int x, int y) {
    requestFocus();
    int offset = hitTestToOffset(x, y);
    setCursor(offset);
    _selAnchor = offset;   //fija el anchor; el drag genera el rango
    clearSelection();
    return true;
}

bool GTextEditor::onMouseMove(int x, int y) {
    //Solo drag: si no venimos de un mouseDown activo, ignorar (hover puro
    //no debe mover cursor). WidgetRoot mantiene captura hasta mouseUp aunque
    //el puntero salga del bounds — ver widgetroot.cpp mouse capture.
    if (!pressed()) return false;
    int offset = hitTestToOffset(x, y);
    setCursor(offset);
    if (_selAnchor >= 0) extendSelectionToCursor();
    return true;
}

//----- keyboard --------------------------------------------------------------

bool GTextEditor::onKeyEvent(unsigned int keycode, unsigned int modifiers,
                             unsigned int codepoint, bool pressed) {
    if (!pressed) return true;
    bool selecting = (modifiers & MOD_SHIFT) != 0;
    bool ctrl      = (modifiers & MOD_CTRL)  != 0;

    //Ctrl+A: seleccionar todo. Antes del switch para no colisionar con
    //el default (insertChar de 'a').
    if (ctrl && keycode == KEY_A) {
        _selAnchor = 0;
        setCursor(_length);
        select(0, _length);
        return true;
    }
    //Ctrl+C/X/V clipboard — antes del switch por misma razon.
    if (ctrl && keycode == KEY_C) { copyToClipboard();    return true; }
    if (ctrl && keycode == KEY_X) { cutToClipboard();     return true; }
    if (ctrl && keycode == KEY_V) { pasteFromClipboard(); return true; }

    switch (keycode) {
        case KEY_LEFT:
            if (ctrl) moveCursorWordLeft (selecting);
            else      moveCursorWithSelect(-1, selecting);
            return true;
        case KEY_RIGHT:
            if (ctrl) moveCursorWordRight(selecting);
            else      moveCursorWithSelect(+1, selecting);
            return true;
        case KEY_UP:    moveCursorVerticalWithSelect(-1, selecting); return true;
        case KEY_DOWN:  moveCursorVerticalWithSelect(+1, selecting); return true;
        case KEY_HOME:  moveCursorHomeWithSelect(selecting); return true;
        case KEY_END:   moveCursorEndWithSelect (selecting); return true;

        case KEY_BACKSPACE:
            if (hasSelection())      eraseRange(_selStart, _selEnd);
            else if (_cursor > 0)    eraseRange(_cursor - 1, _cursor);
            _selAnchor = -1;
            return true;
        case KEY_DELETE:
            if (hasSelection())          eraseRange(_selStart, _selEnd);
            else if (_cursor < _length)  eraseRange(_cursor, _cursor + 1);
            _selAnchor = -1;
            return true;

        case KEY_ENTER:
            //Hook: si la subclase consume Enter (GLineEdit), no insertamos.
            //Sino cae en el default multi-line — insertar '\n'.
            if (!onEnterKey()) {
                if (hasSelection()) eraseRange(_selStart, _selEnd);
                insertChar('\n');
                _selAnchor = -1;
            }
            return true;

        default:
            if (codepoint != 0 && codepoint != 0xFFFFFFFF && acceptsChar(codepoint)) {
                //Overtype de seleccion: borrar rango antes de insertar.
                if (hasSelection()) eraseRange(_selStart, _selEnd);
                insertChar(codepoint);
                _selAnchor = -1;
            }
            return true;
    }
}

//----- paint ------------------------------------------------------------------
//Estructura: onPaint del base pinta chrome (background/border/placeholder/
//cursor/focoOutline) y delega texto+seleccion a hooks virtuales. GTextBox
//override paintText/paintSelection para iterar por lineas.

void GTextEditor::onPaint(PaintContext& ctx) {
    if (!ctx.canvas || !ctx.theme) return;
    const TextEditorStyle& s = ctx.theme->textEditor;
    bool focused  = hasFocus();
    bool disabled = !enabled();

    //Background + border.
    Gcolor bg     = disabled ? s.backgroundDisabled : s.background;
    Gcolor border = focused  ? s.borderFocused      : s.border;
    ctx.canvas->drawRectBorder(ctx.widgetRect, bg, border);

    if (!_font) return;

    //Placeholder cuando esta vacio y sin foco — corto circuito.
    if (_length == 0 && !focused && _placeholder.Lenght() > 0) {
        int padX = s.padding - _scrollX;
        int padY = s.padding - _scrollY;
        Grect textRect(ctx.widgetRect.x() + padX,
                       ctx.widgetRect.top() + padY,
                       ctx.widgetRect.width()  - 2 * s.padding,
                       ctx.widgetRect.height() - 2 * s.padding);
        ctx.canvas->drawText(textRect, 0, _font,
                             const_cast<string&>(_placeholder), s.placeholder,
                             talignNone);
        return;
    }

    //Seleccion primero — el texto va encima. Subclase multi-line hace N rects.
    if (hasSelection()) paintSelection(ctx);

    //Texto — solo si hay contenido. Subclase multi-line itera por lineas.
    if (_length > 0) paintText(ctx);

    //Cursor (solo si focused y blinkOn). offsetToPixel es virtual — GTextBox
    //devuelve coords correctas para el cursor en su linea.
    if (focused && _blinkOn) {
        int cx, cy;
        offsetToPixel(_cursor, cx, cy);
        cx += ctx.widgetRect.x();
        cy += ctx.widgetRect.top();
        Grect cur(cx, cy, 1, _font->height);
        ctx.canvas->drawRect(cur, s.cursor);
    }
}

void GTextEditor::paintText(PaintContext& ctx) {
    //Default single-line: 1 solo drawText con todo el buffer. Los subclases
    //multi-line override para iterar por '\n'.
    const TextEditorStyle& s = ctx.theme->textEditor;
    Gcolor fg = enabled() ? s.text : s.textDisabled;
    int padX  = s.padding - _scrollX;
    int padY  = s.padding - _scrollY;
    Grect textRect(ctx.widgetRect.x() + padX,
                   ctx.widgetRect.top() + padY,
                   ctx.widgetRect.width()  - 2 * s.padding,
                   ctx.widgetRect.height() - 2 * s.padding);
    string tmp(_buf);
    ctx.canvas->drawText(textRect, 0, _font, tmp, fg, talignNone);
}

void GTextEditor::paintSelection(PaintContext& ctx) {
    //Default single-line: un solo rect. Multi-line override para N rects.
    const TextEditorStyle& s = ctx.theme->textEditor;
    int step  = _font->width + _font->spaceSeparator;
    int selX0 = ctx.widgetRect.x()  + s.padding + _selStart * step - _scrollX;
    int selX1 = ctx.widgetRect.x()  + s.padding + _selEnd   * step - _scrollX;
    int selY  = ctx.widgetRect.top() + s.padding - _scrollY;
    Grect selRect(selX0, selY, selX1 - selX0, _font->height);
    ctx.canvas->drawRect(selRect, s.selection);
}
