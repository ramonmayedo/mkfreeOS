#ifndef ITEXTVIEWPORT_H
#define ITEXTVIEWPORT_H

//Viewport sobre una superficie de texto: define QUE FILAS del surface se
//muestran en el viewport visible. Genericos — usable en terminal, editor,
//log viewer, diff viewer.
//
//No conoce cursor ni pixeles. Solo mantiene un rango [offsetRow, offsetRow+rows)
//sobre el surface + operaciones de scroll.
class ITextViewport {
public:
    virtual ~ITextViewport() {}
    virtual void resize(int cols, int rows) = 0;
    virtual void scrollBy(int lines) = 0;
    virtual void snapToBottom() = 0;
    //Ajusta offsetRow para que absRow quede dentro del viewport (bottom
    //preferentemente). No-op si ya visible.
    virtual void ensureVisible(int absRow) = 0;
    virtual int  offsetRow()   const = 0;
    virtual int  visibleRows() const = 0;
    virtual int  visibleCols() const = 0;
    virtual bool contains(int absRow) const = 0;
};

#endif
