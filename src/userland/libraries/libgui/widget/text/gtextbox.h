#ifndef GTEXTBOX_H
#define GTEXTBOX_H
#include "gtexteditor.h"

class GScrollBar;

//Editor de texto multi-linea. Hereda todo el motor de edicion de
//GTextEditor y sobreescribe solo lo que cambia con la 2da dimension:
//  - acceptsChar: incluye '\n'
//  - moveCursorUp/Down: navegan entre lineas manteniendo columna
//  - hitTestToOffset / offsetToPixel: layout por linea
//  - paintText / paintSelection: iteran por lineas
//  - ensureCursorVisible: scroll vertical automatico cuando cursor sale
//
//Ademas monta un GScrollBar vertical como child en la banda derecha,
//sincronizado bidireccional con _scrollY (drag del thumb, mouse wheel,
//click en flechas). El viewport util del texto se reduce en el ancho
//del bar.
//
//Buffer y cursor unicos son heredados — sin cache de lineStarts en MVP;
//iteracion lineal cada vez (O(n)). Cache y gap buffer llegaran juntos
//cuando aparezca un buffer >2KB.
class GTextBox : public GTextEditor {
public:
    GTextBox(int x, int y, int w, int h);

    //Reposiciona el scrollbar cuando el layout externo cambia el tamano.
    void onResize() override;
    //Wheel del mouse escrollea 3 lineas.
    bool onMouseWheel(int delta) override;

protected:
    //Acepta '\n' ademas de los chars del base. Enter cae al default del
    //base (onEnterKey() = false → insertChar('\n')) — no hay que override.
    bool acceptsChar(unsigned int cp) override {
        if (cp == '\n') return true;
        return GTextEditor::acceptsChar(cp);
    }

    //Navegacion vertical
    void moveCursorUp()   override;
    void moveCursorDown() override;

    //Layout multi-linea
    int  hitTestToOffset(int x, int y) override;
    void offsetToPixel  (int offset, int& outX, int& outY) override;

    //Paint por linea (texto + seleccion multi-linea)
    void paintText     (PaintContext& ctx) override;
    void paintSelection(PaintContext& ctx) override;

    //Ajusta _scrollY para mantener el cursor dentro del viewport vertical.
    void ensureCursorVisible() override;

protected:
    //Helpers de linea. Iteracion lineal sobre el buffer — sin cache.
    //Protected: GRichEdit los usa desde su paintText char-por-char.
    int  lineOfOffset(int offset) const;
    int  lineStart   (int line)   const;
    int  lineEnd     (int line)   const;   //exclusive; no incluye '\n'
    int  lineCount() const;

private:
    //Sincroniza el estado del scrollbar (min/max/pageSize/value) con
    //el estado actual del contenido y scroll. Idempotente.
    void syncScrollBar();
    //Callback que _vBar dispara al arrastrar el thumb, click en flechas o
    //track. Static — GScrollBar::valueChanged es WidgetCallback*.
    static void onScrollBarChanged(IWidget* sender);

    //Ancho util del viewport de texto (bounds.width - scrollbar.thickness).
    int viewportContentWidth() const;
    //Alto total del contenido en pixels: lineCount * lineH + 2*padding.
    int totalContentPx() const;

    GScrollBar* _vBar;   //owned via addChild (arbol de widgets)
};

#endif
