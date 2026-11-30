#ifndef TERMINALRENDERER_H
#define TERMINALRENDERER_H

class ITextSurface;
class ITextViewport;
class TextCursor;

//Interface del backend de pixeles (definido en terminal.h).
class ITerminalRenderer;

//Rasteriza celdas de un ITextSurface (via ITextViewport) a un pixel buffer.
//Pinta el cursor XOR encima de la posicion actual.
//
//NO toma locks — el caller (Terminal fachada) es responsable.
class TerminalRenderer {
public:
    TerminalRenderer(ITerminalRenderer* backend);
    ~TerminalRenderer();

    int  init(int w, int h, int stride);
    int  loadFont(const char* path);
    int  fontW()   const { return _fontW; }
    int  fontH()   const { return _fontH; }
    int  fontSep() const { return _fontSep; }
    int  computeCols() const;
    int  computeRows() const;

    void setSize(int w, int h, int stride);

    //Frame incremental: rasteriza lineas dirty visibles + repinta cursor.
    void render(ITextSurface* surface, ITextViewport* viewport, TextCursor* cursor);

    //Frame completo: limpia buffer + rasteriza TODO el viewport + cursor.
    void redrawAll(ITextSurface* surface, ITextViewport* viewport, TextCursor* cursor);

    void backgroundFill(int color);
    void ensureCursorHidden();

private:
    void rasterizeLine(ITextSurface* surface, int absRow, int viewRow);
    void drawGlyph(int px, int py, char ch, int fg, int bg);
    void xorCursorAt(int viewCol, int viewRow);
    void syncCursor(ITextViewport* viewport, TextCursor* cursor);
    void markPixelDirty(int x, int y, int w, int h);
    void flushPixelDirty();

    ITerminalRenderer* _backend;
    int  *_buffer;
    int   _width, _height, _stride;
    int  *_glyphs;
    int   _fontW, _fontH, _fontSep, _fontCount;

    int   _pxDirtyX1, _pxDirtyY1, _pxDirtyX2, _pxDirtyY2;
    bool  _pxIsDirty;

    bool  _cursorPainted;
    int   _cursorPaintCol, _cursorPaintRow;
};

#endif
