#ifndef TEXTGRID_H
#define TEXTGRID_H

#include "itextsurface.h"

//Implementacion concreta de ITextSurface: matriz de TextCell con crecimiento
//dinamico (doubling) hasta un tope duro. Al alcanzar el tope, descarta la
//fila mas vieja (FIFO memmove) y notifica DiscardCb.
class TextGrid : public ITextSurface {
public:
    TextGrid(int cols, int initialRows, int defaultFg, int defaultBg);
    ~TextGrid();

    int   cols()      const { return _cols; }
    int   totalRows() const { return _totalRows; }

    TextCell& at(int absRow, int col);
    void      setCell(int absRow, int col, char ch, int fg, int bg);
    void      clearLine(int absRow);
    int       appendLine();
    void      reset(int cols, int defaultFg, int defaultBg);

    bool      isLineDirty(int absRow) const;
    void      markLineDirty(int absRow);
    void      clearAllDirty();

    void      setChangeListener (ChangeCb  cb, void* user) { _changeCb  = cb; _changeUser  = user; }
    void      setDiscardListener(DiscardCb cb, void* user) { _discardCb = cb; _discardUser = user; }

    static const int MAX_ROWS = 10000;

private:
    void  growIfNeeded();
    void  fillRow(int r);
    void  notifyChange(int absRow);
    TextCell* _cells;
    bool*     _lineDirty;
    int       _cols;
    int       _totalRows;
    int       _cap;
    int       _defaultFg, _defaultBg;
    ChangeCb  _changeCb;
    void*     _changeUser;
    DiscardCb _discardCb;
    void*     _discardUser;
};

#endif
