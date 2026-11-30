//Motor del terminal — fachada que compone:
//  AnsiParser + TextGrid + TextViewport + TextCursor + TerminalRenderer.
//
//Todos los "text primitives" (grid/viewport/cursor/parser) viven en
//library/text/ y son reusables por editor, log viewer, etc. Este archivo
//solo tiene lo especifico del terminal: fachada + orquestacion + adapter
//del parser + LineEditor + shell reader.

#include "terminal.h"
#include <text/textgrid.h>
#include <text/textviewport.h>
#include <text/textcursor.h>
#include <text/ansiparser.h>
#include <text/iansitarget.h>
#include "terminalrenderer.h"
#include <stdio.h>
#include <unistd.h>
#include <conio.h>

//---- TerminalAnsiTarget ----------------------------------------------------
//Adapter: traduce las operaciones que AnsiParser invoca (IAnsiTarget) a
//mutaciones sobre grid + viewport + cursor. Coordina "cursor sale del
//viewport -> viewport.ensureVisible" tras cada mutacion del cursor.
class TerminalAnsiTarget : public IAnsiTarget {
public:
    TerminalAnsiTarget(TextGrid* g, TextViewport* v, TextCursor* c, int defFg, int defBg)
        : _g(g), _v(v), _c(c), _defFg(defFg), _defBg(defBg) {}
    void putChar(char ch, int fg, int bg) {
        _g->setCell(_c->row(), _c->col(), ch, fg, bg);
        _c->advance();
        _v->ensureVisible(_c->row());
    }
    void newline() {
        _c->newline();
        _v->ensureVisible(_c->row());
    }
    void carriageReturn() { _c->carriageReturn(); }
    void backspace() {
        if (_c->col() > 0) {
            _c->backspace();
            _g->setCell(_c->row(), _c->col(), ' ', _defFg, _defBg);
        }
    }
    void setCursor(int col, int viewRow) {
        _c->set(col, _v->offsetRow() + viewRow);
        _v->ensureVisible(_c->row());
    }
    void clearScreen(int fg, int bg) {
        //Limpia TODO el grid + reset navegacion. Cursor al top absoluto (0,0)
        //y viewport a offsetRow=0 — asi cualquier resize posterior mantiene
        //el cursor en la primera fila del viewport visible.
        int total = _g->totalRows();
        for (int r = 0; r < total; r++)
            for (int c = 0; c < _g->cols(); c++)
                _g->setCell(r, c, ' ', fg, bg);
        _c->set(0, 0);
        _v->ensureVisible(0);
    }
    void setDefaults(int fg, int bg) { _defFg = fg; _defBg = bg; }
private:
    TextGrid*     _g;
    TextViewport* _v;
    TextCursor*   _c;
    int           _defFg, _defBg;
};

//---- LineEditor -------------------------------------------------------------
//Sin macros para flechas — la API es dual (feedChar vs feedSpecial). Los
//control chars ASCII (Enter/Backspace/Tab) SI son texto y entran por feedChar.
#define KEY_ENTER  0x0A
#define KEY_BACKSP 0x08
#define KEY_TAB    0x09

int g_shellFd = -1;

class LineEditor {
public:
    LineEditor(Terminal* t)
        : term(t), lineLen(0), linePos(0),
          startCol(0), startRow(0), maxLineLen(0),
          historyCount(0), historyIdx(-1) {
        for (int i = 0; i < 256; i++) lineBuf[i] = 0;
    }
    void begin(const char* prompt);
    void feedChar   (int c);
    void feedSpecial(SpecialKey k);

private:
    Terminal* term;
    char      lineBuf[256];
    int       lineLen, linePos;
    int       startCol, startRow;
    int       maxLineLen;
    static const int HISTORY_MAX = 32;
    char      history[HISTORY_MAX][256];
    int       historyCount, historyIdx;

    void redrawLine();
    void loadHistory(int idx);
    void commitLine();
};

//---- Callbacks --------------------------------------------------------------

static void blinkCallback(void* arg) { ((Terminal*) arg)->toggleCursor(); }
static void flushCallback(void* arg) { ((Terminal*) arg)->flushDirty();   }

//Discard listener: cuando el grid tira una fila vieja, cursor+viewport
//deben desplazarse -1 en coords absolutas para mantener alineamiento.
struct DiscardCtx { TextCursor* c; TextViewport* v; };
static DiscardCtx g_discardCtx;   //hay un solo terminal por proceso
static void discardTrampoline(void* /*user*/, int n) {
    if (g_discardCtx.c) g_discardCtx.c->shiftBy(n);
    if (g_discardCtx.v) g_discardCtx.v->shiftBy(n);
}

//---- Terminal (fachada) ----------------------------------------------------

Terminal::Terminal()
    : _backend(0), _input(0), _timer(0),
      _blinkTimerId(-1), _flushTimerId(-1), _editor(0),
      _grid(0), _viewport(0), _cursor(0), _parser(0), _target(0), _renderer(0),
      _defaultFg(0x00E0E0E0), _defaultBg(0x00101828) {
    pthread_mutex_init(&_mutex, 0);
}

Terminal::~Terminal() {
    delete _parser;
    delete _target;
    delete _cursor;
    delete _viewport;
    delete _grid;
    delete _renderer;
    delete _editor;
    pthread_mutex_destroy(&_mutex);
}

void Terminal::initialize(ITerminalRenderer* r, ITerminalInput* i, ITimerService* t) {
    _backend  = r; _input = i; _timer = t;
    _renderer = new TerminalRenderer(_backend);
    _editor   = new LineEditor(this);
    _blinkTimerId = _timer->addTimer(500, blinkCallback, this, /*periodic*/ true);
    _flushTimerId = _timer->addTimer( 16, flushCallback, this, /*periodic*/ true);
}

int Terminal::init(int width, int height, int stride) {
    return _renderer ? _renderer->init(width, height, stride) : -1;
}

int Terminal::loadFont(const char* path) {
    if (!_renderer) return -1;
    int rc = _renderer->loadFont(path);
    if (rc != 0) return rc;
    int cols = _renderer->computeCols();
    int rows = _renderer->computeRows();
    if (cols <= 0 || rows <= 0) return -1;
    delete _parser; delete _target; delete _cursor; delete _viewport; delete _grid;
    _grid     = new TextGrid(cols, rows, _defaultFg, _defaultBg);
    _viewport = new TextViewport(_grid, cols, rows);
    _cursor   = new TextCursor(_grid);
    _target   = new TerminalAnsiTarget(_grid, _viewport, _cursor, _defaultFg, _defaultBg);
    _parser   = new AnsiParser(_target, _defaultFg, _defaultBg);
    //Discard listener: grid → shift cursor + viewport.
    g_discardCtx.c = _cursor; g_discardCtx.v = _viewport;
    _grid->setDiscardListener(discardTrampoline, 0);
    return 0;
}

//---- API publica: lock + delegate + unlock ---------------------------------

void Terminal::backgroundColor(int color) {
    pthread_mutex_lock(&_mutex);
    _defaultBg = color;
    if (_parser) _parser->setDefaultColors(_parser->currentFg(), color);
    if (_target) _target->setDefaults(_defaultFg, color);
    if (_renderer) _renderer->backgroundFill(color);
    if (_renderer && _grid && _viewport && _cursor)
        _renderer->render(_grid, _viewport, _cursor);
    pthread_mutex_unlock(&_mutex);
}

void Terminal::setColor(int fg, int bg) {
    pthread_mutex_lock(&_mutex);
    _defaultFg = fg; _defaultBg = bg;
    if (_parser) _parser->setDefaultColors(fg, bg);
    if (_target) _target->setDefaults(fg, bg);
    pthread_mutex_unlock(&_mutex);
}

void Terminal::setCursor(int col, int row) {
    pthread_mutex_lock(&_mutex);
    if (_renderer) _renderer->ensureCursorHidden();
    if (_cursor) _cursor->set(col, row);
    if (_viewport && _cursor) _viewport->ensureVisible(_cursor->row());
    pthread_mutex_unlock(&_mutex);
}

void Terminal::hideCursor() {
    pthread_mutex_lock(&_mutex);
    if (_renderer) _renderer->ensureCursorHidden();
    if (_cursor) _cursor->setVisible(false);
    pthread_mutex_unlock(&_mutex);
}

void Terminal::toggleCursor() {
    pthread_mutex_lock(&_mutex);
    if (_cursor) _cursor->setVisible(!_cursor->visible());
    if (_renderer && _grid && _viewport && _cursor)
        _renderer->render(_grid, _viewport, _cursor);
    pthread_mutex_unlock(&_mutex);
}

int Terminal::getCursorCol() {
    pthread_mutex_lock(&_mutex);
    int v = _cursor ? _cursor->col() : 0;
    pthread_mutex_unlock(&_mutex);
    return v;
}

int Terminal::getCursorRow() {
    pthread_mutex_lock(&_mutex);
    int v = _cursor ? _cursor->row() : 0;   //ABSOLUTO
    pthread_mutex_unlock(&_mutex);
    return v;
}

int Terminal::getCols() const { return _viewport ? _viewport->visibleCols() : 0; }
int Terminal::getRows() const { return _viewport ? _viewport->visibleRows() : 0; }

int Terminal::getViewportTop() const {
    return _viewport ? _viewport->offsetRow() : 0;
}

int Terminal::getTotalRows() const {
    return _grid ? _grid->totalRows() : 0;
}

//Salto absoluto: mueve el viewport para que absRow quede al top. Clampea a
//[0, totalRows - visibleRows]. Reraster el viewport ahora — el flushDirty
//timer subsiguiente empuja los pixels al backend.
void Terminal::setViewportTop(int absRow) {
    if (!_viewport || !_grid) return;
    pthread_mutex_lock(&_mutex);
    int visible = _viewport->visibleRows();
    int total   = _grid->totalRows();
    int maxTop  = total > visible ? total - visible : 0;
    if (absRow < 0)      absRow = 0;
    if (absRow > maxTop) absRow = maxTop;
    int delta = absRow - _viewport->offsetRow();
    if (delta != 0) {
        _viewport->scrollBy(delta);
        if (_renderer && _cursor)
            _renderer->render(_grid, _viewport, _cursor);
    }
    pthread_mutex_unlock(&_mutex);
}

void Terminal::putChar(char c) {
    pthread_mutex_lock(&_mutex);
    if (_parser) _parser->feed(c);
    pthread_mutex_unlock(&_mutex);
}

void Terminal::print(const char* s) {
    if (!s) return;
    pthread_mutex_lock(&_mutex);
    if (_parser) for (const char* p = s; *p; p++) _parser->feed(*p);
    pthread_mutex_unlock(&_mutex);
}

void Terminal::drawChar(int col, int row, char ch, int fg, int bg) {
    pthread_mutex_lock(&_mutex);
    if (_grid) _grid->setCell(row, col, ch, fg, bg);   //row absoluto
    pthread_mutex_unlock(&_mutex);
}

void Terminal::drawText(int col, int row, const char* s, int fg, int bg) {
    if (!s) return;
    pthread_mutex_lock(&_mutex);
    if (_grid) {
        int c = col;
        for (const char* p = s; *p; p++) _grid->setCell(row, c++, *p, fg, bg);
    }
    pthread_mutex_unlock(&_mutex);
}

void Terminal::clear() {
    pthread_mutex_lock(&_mutex);
    if (_grid) {
        int total = _grid->totalRows();
        for (int r = 0; r < total; r++) _grid->clearLine(r);
    }
    if (_cursor && _viewport) _cursor->set(0, _viewport->offsetRow());
    if (_renderer && _grid && _viewport && _cursor)
        _renderer->redrawAll(_grid, _viewport, _cursor);
    pthread_mutex_unlock(&_mutex);
}

void Terminal::redraw() {
    pthread_mutex_lock(&_mutex);
    if (_renderer && _grid && _viewport && _cursor)
        _renderer->redrawAll(_grid, _viewport, _cursor);
    pthread_mutex_unlock(&_mutex);
}

void Terminal::flushDirty() {
    pthread_mutex_lock(&_mutex);
    if (_renderer && _grid && _viewport && _cursor)
        _renderer->render(_grid, _viewport, _cursor);
    pthread_mutex_unlock(&_mutex);
}

void Terminal::resize(int newWidth, int newHeight, int newStride) {
    pthread_mutex_lock(&_mutex);
    if (_renderer) _renderer->setSize(newWidth, newHeight, newStride);
    int cols = _renderer ? _renderer->computeCols() : 0;
    int rows = _renderer ? _renderer->computeRows() : 0;
    if (cols > 0 && rows > 0 && _viewport) {
        _viewport->resize(cols, rows);
        //Post-resize: mantener cursor visible.
        if (_cursor) _viewport->ensureVisible(_cursor->row());
    }
    if (_renderer && _grid && _viewport && _cursor)
        _renderer->redrawAll(_grid, _viewport, _cursor);
    pthread_mutex_unlock(&_mutex);
}

void Terminal::feedChar(int cp) {
    if (_editor) _editor->feedChar(cp);
}

void Terminal::feedSpecial(SpecialKey k) {
    if (_editor) _editor->feedSpecial(k);
}

void Terminal::beginLineEditor(const char* prompt) {
    if (_editor) _editor->begin(prompt);
}

//---- LineEditor (implementacion) -------------------------------------------

void LineEditor::begin(const char* prompt) {
    if (prompt) term->print(prompt);
    startCol = term->getCursorCol();
    startRow = term->getCursorRow();
    lineLen = 0; linePos = 0; maxLineLen = 0; historyIdx = -1;
}

void LineEditor::redrawLine() {
    term->hideCursor();
    if (lineLen > maxLineLen) maxLineLen = lineLen;
    int limit = maxLineLen;
    int cols = term->getCols();
    if (startCol + limit >= cols) limit = cols - startCol - 1;
    for (int i = 0; i < limit; i++) {
        char c = (i < lineLen) ? lineBuf[i] : ' ';
        term->drawChar(startCol + i, startRow, c, 0x00E0E0E0, 0x00101828);
    }
    maxLineLen = lineLen;
    term->setCursor(startCol + linePos, startRow);
}

void LineEditor::loadHistory(int idx) {
    if (idx < 0 || idx >= historyCount) return;
    int i = 0;
    while (i < 255 && history[idx][i]) { lineBuf[i] = history[idx][i]; i++; }
    lineLen = i; linePos = lineLen;
    redrawLine();
}

void LineEditor::commitLine() {
    if (lineLen > 0) {
        if (historyCount < HISTORY_MAX) {
            for (int i = 0; i < lineLen; i++) history[historyCount][i] = lineBuf[i];
            history[historyCount][lineLen] = 0;
            historyCount++;
        } else {
            for (int r = 0; r < HISTORY_MAX - 1; r++)
                for (int c = 0; c < 256; c++) history[r][c] = history[r + 1][c];
            for (int i = 0; i < lineLen; i++) history[HISTORY_MAX - 1][i] = lineBuf[i];
            history[HISTORY_MAX - 1][lineLen] = 0;
        }
    }
    term->putChar('\n');
    if (g_shellFd >= 0) {
        if (lineLen > 0) write(g_shellFd, lineBuf, lineLen);
        char nl = '\n';
        write(g_shellFd, &nl, 1);
    } else {
        term->print("> ");
    }
    startCol = term->getCursorCol();
    startRow = term->getCursorRow();
    lineLen = 0; linePos = 0; maxLineLen = 0; historyIdx = -1;
}

void LineEditor::feedChar(int c) {
    if (lineLen == 0 && historyIdx < 0) {
        startCol = term->getCursorCol();
        startRow = term->getCursorRow();
    }
    //Solo texto: control chars ASCII (Enter/Backspace/Tab) + imprimibles
    //Latin-1. Flechas/HOME/END pasan por feedSpecial, no aqui.
    switch (c) {
        case KEY_ENTER:
            commitLine();
            return;
        case KEY_BACKSP:
            if (linePos > 0) {
                for (int i = linePos - 1; i < lineLen - 1; i++) lineBuf[i] = lineBuf[i + 1];
                lineLen--; linePos--;
                lineBuf[lineLen] = 0;
                redrawLine();
            }
            return;
        case KEY_TAB:
            //TODO: autocomplete. Por ahora se ignora silenciosamente.
            return;
        default: break;
    }
    //Imprimible: ASCII visible + Latin-1 (n, tildes, simbolos AltGr).
    if (c >= 0x20 && c <= 0xFF && lineLen < 255) {
        for (int i = lineLen; i > linePos; i--) lineBuf[i] = lineBuf[i - 1];
        lineBuf[linePos++] = (char) c;
        lineLen++;
        lineBuf[lineLen] = 0;
        redrawLine();
    }
}

void LineEditor::feedSpecial(SpecialKey k) {
    if (lineLen == 0 && historyIdx < 0) {
        startCol = term->getCursorCol();
        startRow = term->getCursorRow();
    }
    switch (k) {
        case SK_LEFT:
            if (linePos > 0) { linePos--; term->setCursor(startCol + linePos, startRow); }
            break;
        case SK_RIGHT:
            if (linePos < lineLen) { linePos++; term->setCursor(startCol + linePos, startRow); }
            break;
        case SK_UP:
            if (historyCount > 0) {
                if (historyIdx < 0)      historyIdx = historyCount - 1;
                else if (historyIdx > 0) historyIdx--;
                loadHistory(historyIdx);
            }
            break;
        case SK_DOWN:
            if (historyIdx >= 0) {
                if (historyIdx < historyCount - 1) { historyIdx++; loadHistory(historyIdx); }
                else { historyIdx = -1; lineLen = 0; linePos = 0; redrawLine(); }
            }
            break;
        //HOME/END/PageUp/Down/Delete/Insert: sin implementar aun.
        default: break;
    }
}

//---- Shell reader thread ---------------------------------------------------

void* shellReaderThreadFn(void* arg) {
    Terminal* t = (Terminal*) arg;
    while (true) {
        char buf[64];
        int n = read(g_shellFd, buf, sizeof(buf));
        if (n <= 0) { msleep(50); continue; }
        for (int i = 0; i < n; i++) t->putChar(buf[i]);
    }
    return 0;
}
