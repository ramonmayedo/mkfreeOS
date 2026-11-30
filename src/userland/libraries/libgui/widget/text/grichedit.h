#ifndef GRICHEDIT_H
#define GRICHEDIT_H
#include "gtextbox.h"
#include "../../basics/gcolor.h"

//Rango de texto con estilo. Los spans son ordenados por `from` y NUNCA
//se solapan entre si — invariante mantenido por mutateRange + coalesce.
struct StyleSpan {
    int    from;      //inclusive
    int    to;        //exclusive
    Gcolor color;
    bool   bold;
    bool   underline;

    bool sameStyle(const StyleSpan& o) const {
        return bold == o.bold && underline == o.underline
            && color.valColor() == o.color.valColor();
    }
};

//Editor con formato por rangos. Hereda todo el motor de GTextBox
//(multi-linea, scrollbar, blink, seleccion) y agrega:
//  - modelo de spans (color/bold/underline por rango)
//  - paint char-por-char con iputc para aplicar estilos individuales
//  - hooks del base (onCharInserted/onRangeErased) para desplazar spans
//    al mutar el buffer
//
//Alcance MVP: color + bold (double-strike) + underline. Italic queda
//fuera — requiere shear del bitmap en iputc/Gfont.
class GRichEdit : public GTextBox {
public:
    GRichEdit(int x, int y, int w, int h);

    //Aplicar estilo a un rango. Merge automatico con spans existentes;
    //split cuando el rango cae en medio de un span existente.
    void setBold     (int from, int to, bool on);
    void setUnderline(int from, int to, bool on);
    void setColor    (int from, int to, Gcolor c);

    //Atajos para wire con toolbars — aplican al [_selStart, _selEnd).
    //No-op si no hay seleccion.
    void applyBoldToSelection     (bool on);
    void applyUnderlineToSelection(bool on);
    void applyColorToSelection    (Gcolor c);

    //Consulta el estilo efectivo en un offset. Retorna default si no hay
    //span cubriendo esa posicion.
    Gcolor colorAt    (int offset) const;
    bool   boldAt     (int offset) const;
    bool   underlineAt(int offset) const;

protected:
    //Paint char-por-char (iputc) — permite color/bold/underline por char.
    void paintText(PaintContext& ctx) override;

    //Hooks del base — sincronizar spans con el buffer.
    void onCharInserted(int offset)        override;
    void onRangeErased (int from, int to)  override;

private:
    static const int MAX_SPANS = 64;

    //Que atributo aplica mutateRange. Bit-packed en un byte para claridad.
    enum MutationKind { MUT_BOLD = 1, MUT_UNDERLINE = 2, MUT_COLOR = 4 };

    StyleSpan _spans[MAX_SPANS];
    int       _spanCount;
    Gcolor    _defaultColor;   //placeholder — el color real se lee del theme en paint

    //Encuentra el indice del span que contiene `offset`, o -1 si ninguno.
    int findSpanIndex(int offset) const;
    //Aplica el estilo indicado al rango [from, to). Split de spans que
    //crucen los bordes; insert de spans nuevos para huecos; coalesce al final.
    void mutateRange(int from, int to, int kind, bool value, Gcolor c);
    //Inserta un span en la posicion `idx`, desplazando los demas.
    //Retorna false si se llena la tabla.
    bool insertSpanAt(int idx, const StyleSpan& s);
    //Remueve el span en la posicion `idx`.
    void removeSpanAt(int idx);
    //Merge de spans consecutivos con mismo estilo (y contiguos: to == from).
    void coalesce();
};

#endif
