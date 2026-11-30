#ifndef ITEXTSURFACE_H
#define ITEXTSURFACE_H

#include "textcell.h"

//Superficie de texto: matriz de TextCell direccionable por fila absoluta.
//Interfaz generica — la implementacion concreta decide storage (matrix fija,
//ring buffer, scrollback + growth, memoria compartida...). Consumers pueden
//ser TerminalScreen, EditorDocument, LogViewerBuffer.
//
//NO toma locks — el caller es responsable de sincronizacion.
class ITextSurface {
public:
    typedef void (*ChangeCb) (void* user, int absRow);
    typedef void (*DiscardCb)(void* user, int discardedCount);

    virtual ~ITextSurface() {}

    virtual int   cols()      const = 0;
    virtual int   totalRows() const = 0;

    virtual TextCell& at(int absRow, int col) = 0;
    virtual void      setCell(int absRow, int col, char ch, int fg, int bg) = 0;
    virtual void      clearLine(int absRow) = 0;
    virtual int       appendLine() = 0;
    virtual void      reset(int cols, int defaultFg, int defaultBg) = 0;

    virtual bool      isLineDirty(int absRow) const = 0;
    virtual void      markLineDirty(int absRow) = 0;
    virtual void      clearAllDirty() = 0;

    virtual void      setChangeListener (ChangeCb  cb, void* user) = 0;
    virtual void      setDiscardListener(DiscardCb cb, void* user) = 0;
};

#endif
