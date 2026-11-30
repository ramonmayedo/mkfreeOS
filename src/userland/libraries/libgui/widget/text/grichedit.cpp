#include "grichedit.h"
#include "../../basics/canvasPainter.h"
#include "../core/theme.h"
#include "../core/paintcontext.h"

static const int kPadding = 4;

GRichEdit::GRichEdit(int x, int y, int w, int h)
    : GTextBox(x, y, w, h),
      _spanCount(0),
      _defaultColor(0x11, 0x11, 0x11) {}

//----- consulta ---------------------------------------------------------------

int GRichEdit::findSpanIndex(int offset) const {
    //Scan lineal — spans ordenados, se puede binsearch cuando aparezca N grande.
    for (int i = 0; i < _spanCount; i++) {
        if (offset >= _spans[i].from && offset < _spans[i].to) return i;
    }
    return -1;
}

Gcolor GRichEdit::colorAt(int offset) const {
    int idx = findSpanIndex(offset);
    return idx >= 0 ? _spans[idx].color : _defaultColor;
}

bool GRichEdit::boldAt(int offset) const {
    int idx = findSpanIndex(offset);
    return idx >= 0 ? _spans[idx].bold : false;
}

bool GRichEdit::underlineAt(int offset) const {
    int idx = findSpanIndex(offset);
    return idx >= 0 ? _spans[idx].underline : false;
}

//----- manipulacion de la tabla ----------------------------------------------

bool GRichEdit::insertSpanAt(int idx, const StyleSpan& s) {
    if (_spanCount >= MAX_SPANS) return false;
    for (int i = _spanCount; i > idx; i--) _spans[i] = _spans[i - 1];
    _spans[idx] = s;
    _spanCount++;
    return true;
}

void GRichEdit::removeSpanAt(int idx) {
    for (int i = idx; i < _spanCount - 1; i++) _spans[i] = _spans[i + 1];
    _spanCount--;
}

void GRichEdit::coalesce() {
    //Merge consecutivo — spans[i] y spans[i+1] mergean si son contiguos y
    //tienen mismo estilo.
    int i = 0;
    while (i + 1 < _spanCount) {
        if (_spans[i].to == _spans[i + 1].from && _spans[i].sameStyle(_spans[i + 1])) {
            _spans[i].to = _spans[i + 1].to;
            removeSpanAt(i + 1);
        } else {
            i++;
        }
    }
    //Descartar spans vacios (por si quedo alguno con from >= to).
    for (int j = _spanCount - 1; j >= 0; j--) {
        if (_spans[j].from >= _spans[j].to) removeSpanAt(j);
    }
}

//----- mutateRange -----------------------------------------------------------
//Estrategia: split de spans existentes que crucen los bordes del rango,
//aplicar mutacion a todos los spans dentro de [from, to), rellenar huecos
//con spans nuevos, coalesce al final.

void GRichEdit::mutateRange(int from, int to, int kind, bool value, Gcolor c) {
    if (from < 0) from = 0;
    if (to > _length) to = _length;
    if (from >= to) return;

    //Paso 1: split de spans que crucen los bordes.
    for (int i = 0; i < _spanCount; i++) {
        StyleSpan& s = _spans[i];
        //Cruza `from` por la izquierda: partir en dos [s.from, from) y [from, s.to).
        if (s.from < from && s.to > from && s.to <= to) {
            StyleSpan right = s;
            right.from = from;
            s.to       = from;
            if (!insertSpanAt(i + 1, right)) return;
            //no incrementar i — el nuevo right sera procesado en la proxima iter
        }
        //Cruza `to` por la derecha.
        else if (s.from < to && s.to > to && s.from >= from) {
            StyleSpan right = s;
            right.from = to;
            s.to       = to;
            if (!insertSpanAt(i + 1, right)) return;
        }
        //Cubre TODO el rango [from, to): split en 3 [s.from, from), [from, to), [to, s.to).
        else if (s.from < from && s.to > to) {
            StyleSpan mid   = s;
            StyleSpan right = s;
            mid.from   = from; mid.to   = to;
            right.from = to;
            s.to       = from;
            if (!insertSpanAt(i + 1, mid))   return;
            if (!insertSpanAt(i + 2, right)) return;
        }
    }

    //Paso 2: aplicar mutacion a spans dentro de [from, to) + registrar huecos.
    //Recolectar los "runs" dentro del rango — al ir escaneando, si hay hueco
    //entre el fin de un span y el inicio del siguiente, insertamos un span
    //nuevo por el hueco con estilo default + mutacion.
    int cursor = from;
    int i = 0;
    while (i < _spanCount) {
        StyleSpan& s = _spans[i];
        if (s.to <= from) { i++; continue; }        //fuera por la izquierda
        if (s.from >= to) break;                     //fuera por la derecha
        //Aqui s esta enteramente dentro de [from, to) por el split del paso 1.
        //Si hay hueco antes de este span, meter uno nuevo.
        if (s.from > cursor) {
            StyleSpan gap;
            gap.from = cursor;
            gap.to   = s.from;
            gap.color = _defaultColor;
            gap.bold = false; gap.underline = false;
            if (kind == MUT_BOLD)      gap.bold      = value;
            if (kind == MUT_UNDERLINE) gap.underline = value;
            if (kind == MUT_COLOR)     gap.color     = c;
            if (!insertSpanAt(i, gap)) return;
            i++;   //saltar el nuevo, continuar con el original
        }
        //Mutar el span existente.
        if (kind == MUT_BOLD)      _spans[i].bold      = value;
        if (kind == MUT_UNDERLINE) _spans[i].underline = value;
        if (kind == MUT_COLOR)     _spans[i].color     = c;
        cursor = _spans[i].to;
        i++;
    }
    //Hueco final entre el ultimo span y `to`.
    if (cursor < to) {
        StyleSpan gap;
        gap.from = cursor;
        gap.to   = to;
        gap.color = _defaultColor;
        gap.bold = false; gap.underline = false;
        if (kind == MUT_BOLD)      gap.bold      = value;
        if (kind == MUT_UNDERLINE) gap.underline = value;
        if (kind == MUT_COLOR)     gap.color     = c;
        //Buscar posicion de insercion (ordenado por from).
        int pos = _spanCount;
        for (int j = 0; j < _spanCount; j++)
            if (_spans[j].from >= gap.to) { pos = j; break; }
        insertSpanAt(pos, gap);
    }

    coalesce();
}

//----- API publica -----------------------------------------------------------

void GRichEdit::setBold(int from, int to, bool on) {
    mutateRange(from, to, MUT_BOLD, on, Gcolor(0, 0, 0));
    invalidate();
}
void GRichEdit::setUnderline(int from, int to, bool on) {
    mutateRange(from, to, MUT_UNDERLINE, on, Gcolor(0, 0, 0));
    invalidate();
}
void GRichEdit::setColor(int from, int to, Gcolor c) {
    mutateRange(from, to, MUT_COLOR, false, c);
    invalidate();
}

void GRichEdit::applyBoldToSelection(bool on) {
    if (!hasSelection()) return;
    setBold(_selStart, _selEnd, on);
}
void GRichEdit::applyUnderlineToSelection(bool on) {
    if (!hasSelection()) return;
    setUnderline(_selStart, _selEnd, on);
}
void GRichEdit::applyColorToSelection(Gcolor c) {
    if (!hasSelection()) return;
    setColor(_selStart, _selEnd, c);
}

//----- hooks del base --------------------------------------------------------

void GRichEdit::onCharInserted(int offset) {
    //Desplaza spans al insertar un char en `offset`. El char nuevo hereda el
    //estilo del span en el que aterriza si `span.from <= offset < span.to`;
    //spans que empiezan en `offset` se desplazan (el char nuevo queda fuera).
    for (int i = 0; i < _spanCount; i++) {
        StyleSpan& s = _spans[i];
        if (s.from >= offset) s.from++;
        //`s.to > offset` incluye el caso "offset esta DENTRO del span",
        //en el que el char nuevo entra al span (hereda).
        if (s.to > offset)    s.to++;
    }
}

void GRichEdit::onRangeErased(int from, int to) {
    int n = to - from;
    for (int i = _spanCount - 1; i >= 0; i--) {
        StyleSpan& s = _spans[i];
        if (s.to <= from) continue;                //fuera por izquierda
        if (s.from >= to) {                        //fuera por derecha — desplazar
            s.from -= n;
            s.to   -= n;
            continue;
        }
        //Solapa. Clip: la parte a la izquierda de `from` sobrevive; la parte
        //a la derecha de `to` sobrevive (con offsets ajustados).
        int newFrom = s.from < from ? s.from : from;
        int newTo   = s.to > to ? (s.to - n) : (from);
        if (newTo <= newFrom) {
            removeSpanAt(i);
        } else {
            s.from = newFrom;
            s.to   = newTo;
        }
    }
    coalesce();
}

//----- paint char-por-char ---------------------------------------------------

void GRichEdit::paintText(PaintContext& ctx) {
    if (!_font) return;
    const TextEditorStyle& s = ctx.theme->textEditor;
    //Actualizar el default con el color del theme actual — permite temas
    //dark/light sin necesidad de setColor manual.
    _defaultColor = enabled() ? s.text : s.textDisabled;

    int step  = _font->width + _font->spaceSeparator;
    int lineH = _font->height;
    int total = lineCount();

    //Ventana de lineas visibles (misma logica que GTextBox::paintText).
    int firstVisible = _scrollY / lineH;
    if (firstVisible < 0) firstVisible = 0;
    int viewportLines = ctx.widgetRect.height() / lineH + 2;
    int lastVisible = firstVisible + viewportLines;
    if (lastVisible > total) lastVisible = total;

    //iputc quiere coords absolutas (canvas), sumar pointRect. drawText hace
    //esto internamente; iputc no. Ver comentario en canvasPainter.cpp:358.
    int baseX = ctx.widgetRect.x() + kPadding - _scrollX + ctx.canvas->pointRect.x();
    int baseY = ctx.widgetRect.top() + kPadding - _scrollY + ctx.canvas->pointRect.y();

    for (int i = firstVisible; i < lastVisible; i++) {
        int ls = lineStart(i);
        int le = lineEnd(i);
        int y_px = baseY + i * lineH;
        int x_px = baseX;
        for (int off = ls; off < le; off++) {
            Gcolor c = colorAt(off);
            bool   b = boldAt(off);
            bool   u = underlineAt(off);
            char   ch = _buf[off];
            ctx.canvas->iputc(x_px, y_px, c, *_font, ch);
            if (b) {
                //Double-strike: segunda pasada con offset 1px.
                ctx.canvas->iputc(x_px + 1, y_px, c, *_font, ch);
            }
            if (u) {
                //Linea horizontal al fondo del glyph — usa drawRect que ya
                //incluye pointRect. Ojo: drawRect toma coords locales, no
                //absolutas — restar pointRect al pasar el rect.
                Grect ul(x_px - ctx.canvas->pointRect.x(),
                         y_px + lineH - 2 - ctx.canvas->pointRect.y(),
                         step, 1);
                ctx.canvas->drawRect(ul, c);
            }
            x_px += step;
        }
    }
}
