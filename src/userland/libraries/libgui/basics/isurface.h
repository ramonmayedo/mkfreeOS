#ifndef ISURFACE_H
#define ISURFACE_H
#include "grect.h"

//Formato de pixel de la superficie. Hoy solo ARGB8888; los otros son
//placeholders para futuro. El terminal / clientes suelen asumir ARGB8888
//y castean data() a int*; si format() != PF_ARGB8888 el caller es
//responsable de re-interpretar.
enum PixelFormat {
    PF_ARGB8888 = 0,
    PF_RGB565,       //placeholder
    PF_BGRA8888      //placeholder
};

//Superficie de pixeles con geometria explicita, formato y ciclo
//invalidate/present. Separa "mi contenido cambio" (acumular en dirty region)
//de "envialo al compositor" (push coalesceado al final del frame).
//
//El implementador (WindowSurface, MemorySurface, ...) decide como acumular
//y como enviar. El caller (terminal, editor, ...) solo describe cambios y
//pide present cuando corresponda.
class ISurface {
public:
    virtual ~ISurface() {}
    //Puntero crudo al pixel (0,0); castear segun format().
    virtual void*       data()          = 0;
    virtual int         width()  const  = 0;
    virtual int         height() const  = 0;
    //Elementos por fila (ints para ARGB8888). Indexing: data()[y*stride+x].
    virtual int         stride() const  = 0;
    virtual PixelFormat format() const  = 0;
    //rect es non-const& — Grect no es const-safe (Grect(Grect&) requiere copia
    //mutable). Los callers pasan un lvalue.
    virtual void invalidate(Grect& rect) = 0;
    virtual void present() = 0;
    //Acceso rapido a una fila de pixels. Default derivado de data()+stride();
    //subclases con buffer lineal pueden sobrescribir para evitar el mul.
    virtual int* getLine(int y) { return (int*)data() + y * stride(); }
    //Redimensionar la superficie. Default no-op; solo implementaciones
    //con buffer propio (GgraphicsBitmap) reasignan memoria.
    virtual void resizeBitmap(int, int) {}
    //Protocolo SWAP (doble slot SHM, solo en resize):
    //  armSwap()  — arma el swap; present() se suprime hasta swapReady().
    //  swapReady() — copia _local al back slot + envia WINDOW_SWAP_BUFFER.
    //  swapToBack(src, w, h) — copia src al back slot del SHM y flushea.
    //Defaults no-op — solo BufferedSurface y WindowSurface los sobreescriben.
    virtual void armSwap()   {}
    virtual void swapReady() {}
    virtual void swapToBack(const int* /*src*/, int /*w*/, int /*h*/) {}
};

#endif
