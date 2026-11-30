#include "gtextbox.h"
#include "../scrollbar/gscrollbar.h"
#include "../../basics/canvasPainter.h"
#include "../core/theme.h"
#include "../core/paintcontext.h"

//Padding hardcoded — matchea Theme::textEditor.padding default. Ver comentario
//en gtexteditor.cpp/hitTestToOffset sobre por que esta hardcoded.
static const int kPadding = 4;

GTextBox::GTextBox(int x, int y, int w, int h)
    : GTextEditor(x, y, w, h), _vBar(0) {
    //Scrollbar vertical en la banda derecha. Se reposiciona en onResize/paint
    //segun bounds actuales. Ancho inicial 14 = default; el thickness real lo
    //setea el bar al leer el theme en su primer onPaint.
    _vBar = new GScrollBar(w - 14, 0, 14, h, GScrollBar::Vertical);
    _vBar->setMinimum(0);
    _vBar->setValue(0);
    _vBar->valueChanged = onScrollBarChanged;
    addChild(_vBar);
}

//----- scrollbar sync + callback ---------------------------------------------

void GTextBox::onScrollBarChanged(IWidget* sender) {
    //sender es el GScrollBar; su parent es este GTextBox.
    GScrollBar* bar = static_cast<GScrollBar*>(sender);
    IWidget*    p   = bar->parent();
    if (!p) return;
    GTextBox* tb = static_cast<GTextBox*>(p);
    tb->_scrollY = bar->value();
    tb->invalidate();
}

int GTextBox::totalContentPx() const {
    if (!_font) return 0;
    return lineCount() * _font->height + 2 * kPadding;
}

int GTextBox::viewportContentWidth() const {
    int t = _vBar ? _vBar->thickness() : 0;
    int w = _bounds.width() - t;
    return w > 0 ? w : 0;
}

void GTextBox::syncScrollBar() {
    if (!_vBar || !_font) return;
    int total     = totalContentPx();
    int viewport  = _bounds.height();
    int maxScroll = total > viewport ? total - viewport : 0;
    _vBar->setMaximum(maxScroll);
    _vBar->setPageSize(viewport > 0 ? viewport : 1);
    _vBar->setValue(_scrollY);   //clampa internamente
}

void GTextBox::onResize() {
    if (!_vBar) return;
    int t = _vBar->thickness();
    _vBar->setBounds(Grect(_bounds.width() - t, 0, t, _bounds.height()));
    syncScrollBar();
}

bool GTextBox::onMouseWheel(int delta) {
    if (!_vBar) return false;
    int step = _font ? _font->height * 3 : 30;
    //delta positivo = rueda hacia arriba = scroll up = _scrollY menor.
    _vBar->setValue(_vBar->value() - delta * step);
    _scrollY = _vBar->value();
    invalidate();
    return true;
}

//----- helpers de linea ------------------------------------------------------

int GTextBox::lineCount() const {
    //Siempre al menos 1 linea (aunque _length == 0). Cada '\n' abre una nueva.
    int n = 1;
    for (int i = 0; i < _length; i++)
        if (_buf[i] == '\n') n++;
    return n;
}

int GTextBox::lineOfOffset(int offset) const {
    if (offset < 0) offset = 0;
    if (offset > _length) offset = _length;
    int line = 0;
    for (int i = 0; i < offset; i++)
        if (_buf[i] == '\n') line++;
    return line;
}

int GTextBox::lineStart(int line) const {
    if (line <= 0) return 0;
    int cur = 0;
    for (int i = 0; i < _length; i++) {
        if (_buf[i] == '\n') {
            cur++;
            if (cur == line) return i + 1;
        }
    }
    return _length;   //linea fuera de rango: EOF
}

int GTextBox::lineEnd(int line) const {
    int start = lineStart(line);
    for (int i = start; i < _length; i++)
        if (_buf[i] == '\n') return i;
    return _length;
}

//----- navegacion vertical ---------------------------------------------------

void GTextBox::moveCursorUp() {
    int line = lineOfOffset(_cursor);
    if (line == 0) { setCursor(0); return; }
    int col = _cursor - lineStart(line);
    int prevStart = lineStart(line - 1);
    int prevLen   = lineEnd(line - 1) - prevStart;
    if (col > prevLen) col = prevLen;
    setCursor(prevStart + col);
}

void GTextBox::moveCursorDown() {
    int line  = lineOfOffset(_cursor);
    int total = lineCount();
    if (line + 1 >= total) { setCursor(_length); return; }
    int col = _cursor - lineStart(line);
    int nextStart = lineStart(line + 1);
    int nextLen   = lineEnd(line + 1) - nextStart;
    if (col > nextLen) col = nextLen;
    setCursor(nextStart + col);
}

//----- layout multi-linea ----------------------------------------------------

int GTextBox::hitTestToOffset(int x, int y) {
    if (!_font) return _cursor;
    int step  = _font->width + _font->spaceSeparator;
    if (step <= 0) step = 1;
    int lineH = _font->height;
    if (lineH <= 0) lineH = 1;

    //Clampear x al ancho util (por si el usuario clickea en el borde derecho
    //cerca del scrollbar — mejor mapear al ultimo char de la linea).
    int maxX = viewportContentWidth();
    if (x > maxX) x = maxX;

    int line = (y - kPadding + _scrollY) / lineH;
    if (line < 0) line = 0;
    int total = lineCount();
    if (line >= total) line = total - 1;

    int col = (x - kPadding + _scrollX) / step;
    if (col < 0) col = 0;
    int ls = lineStart(line);
    int le = lineEnd(line);
    int maxCol = le - ls;
    if (col > maxCol) col = maxCol;
    return ls + col;
}

void GTextBox::offsetToPixel(int offset, int& outX, int& outY) {
    if (!_font) { outX = 0; outY = 0; return; }
    int step  = _font->width + _font->spaceSeparator;
    int lineH = _font->height;
    int line  = lineOfOffset(offset);
    int col   = offset - lineStart(line);
    outX = kPadding + col  * step  - _scrollX;
    outY = kPadding + line * lineH - _scrollY;
}

//----- scroll ----------------------------------------------------------------

void GTextBox::ensureCursorVisible() {
    if (!_font) return;
    int cx, cy;
    offsetToPixel(_cursor, cx, cy);
    (void) cx;   //horizontal scroll fuera de scope de este MVP
    int viewportH = _bounds.height() - 2 * kPadding;
    int lineH     = _font->height;
    //cy en coords locales al widget (con _scrollY ya restado).
    if (cy < kPadding) {
        _scrollY -= (kPadding - cy);
    } else if (cy + lineH > kPadding + viewportH) {
        _scrollY += (cy + lineH) - (kPadding + viewportH);
    }
    if (_scrollY < 0) _scrollY = 0;
    syncScrollBar();
}

//----- paint por linea -------------------------------------------------------

void GTextBox::paintText(PaintContext& ctx) {
    //Sincroniza el bar por si lineCount cambio (typing, delete). Es cheap.
    syncScrollBar();

    const TextEditorStyle& s = ctx.theme->textEditor;
    Gcolor fg = enabled() ? s.text : s.textDisabled;
    int lineH = _font->height;
    int total = lineCount();

    //Ventana de lineas visibles — evita pintar todo el buffer si es grande.
    int firstVisible = _scrollY / lineH;
    if (firstVisible < 0) firstVisible = 0;
    int viewportLines = ctx.widgetRect.height() / lineH + 2;
    int lastVisible = firstVisible + viewportLines;
    if (lastVisible > total) lastVisible = total;

    //Ancho util reducido por el scrollbar de la derecha.
    int textW = viewportContentWidth() - 2 * kPadding + _scrollX;

    //Buffer temp de una linea. 256 = limite pragmatico; lineas mas largas se
    //truncan en el render (no en el buffer real). Si aparece un caso real
    //>256 chars, subir esto (o migrar a rendering incremental).
    char tmp[257];

    for (int i = firstVisible; i < lastVisible; i++) {
        int ls = lineStart(i);
        int le = lineEnd(i);
        int n  = le - ls;
        if (n <= 0) continue;   //linea vacia — nada que pintar (cursor aparte)
        if (n > 256) n = 256;
        for (int k = 0; k < n; k++) tmp[k] = _buf[ls + k];
        tmp[n] = 0;
        Grect textRect(ctx.widgetRect.x() + kPadding - _scrollX,
                       ctx.widgetRect.top() + kPadding + i * lineH - _scrollY,
                       textW,
                       lineH);
        string sTmp(tmp);
        ctx.canvas->drawText(textRect, 0, _font, sTmp, fg, talignNone);
    }
}

void GTextBox::paintSelection(PaintContext& ctx) {
    const TextEditorStyle& s = ctx.theme->textEditor;
    int step  = _font->width + _font->spaceSeparator;
    int lineH = _font->height;

    int startLine = lineOfOffset(_selStart);
    int endLine   = lineOfOffset(_selEnd);
    //Columnas dentro de cada linea.
    int startCol  = _selStart - lineStart(startLine);
    int endCol    = _selEnd   - lineStart(endLine);

    for (int i = startLine; i <= endLine; i++) {
        int ls    = lineStart(i);
        int le    = lineEnd(i);
        int lineW = le - ls;
        int col0  = (i == startLine) ? startCol : 0;
        int col1  = (i == endLine)   ? endCol   : lineW;
        //Selecciones que abarcan '\n' — pintar un poco extra para indicar
        //el newline (una columna de ancho).
        int extra = (i < endLine) ? 1 : 0;
        int x0 = ctx.widgetRect.x()  + kPadding + col0 * step - _scrollX;
        int x1 = ctx.widgetRect.x()  + kPadding + (col1 + extra) * step - _scrollX;
        int y  = ctx.widgetRect.top() + kPadding + i * lineH - _scrollY;
        Grect r(x0, y, x1 - x0, lineH);
        ctx.canvas->drawRect(r, s.selection);
    }
}
