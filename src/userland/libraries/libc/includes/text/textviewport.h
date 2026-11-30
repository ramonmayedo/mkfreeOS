#ifndef TEXTVIEWPORT_H
#define TEXTVIEWPORT_H

#include "itextviewport.h"

class ITextSurface;

//Implementacion concreta de ITextViewport sobre un ITextSurface. Guarda
//offsetRow (fila absoluta que aparece al top) + dims visibles.
class TextViewport : public ITextViewport {
public:
    TextViewport(ITextSurface* surface, int cols, int rows);

    void resize(int cols, int rows);
    void scrollBy(int lines);
    void snapToBottom();
    void ensureVisible(int absRow);
    int  offsetRow()   const { return _offsetRow; }
    int  visibleRows() const { return _rows; }
    int  visibleCols() const { return _cols; }
    bool contains(int absRow) const {
        return absRow >= _offsetRow && absRow < _offsetRow + _rows;
    }

    ITextSurface* surface() const { return _surface; }
    //Aplicar shift cuando el surface descarto filas (FIFO). Usualmente
    //Terminal orquesta esto tras subscribirse al DiscardCb del surface.
    void shiftBy(int n);

private:
    //Marca todas las filas del viewport visible como dirty en el surface.
    //Necesario cuando offsetRow cambia — las cells viejas del pixel buffer
    //corresponden a otras filas y hay que rerasterizar.
    void markVisibleDirty();
    ITextSurface* _surface;
    int _cols, _rows;
    int _offsetRow;
};

#endif
