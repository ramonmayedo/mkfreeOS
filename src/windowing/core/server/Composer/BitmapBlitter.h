#ifndef BITMAPBLITTER_H
#define BITMAPBLITTER_H
#include <basics/templates.h>

//Wrapper unificado sobre `fastCopy` para todos los composers. Punto unico
//de optimizacion futura (SSE, alineacion, prefetch, tiled copy). Los
//composers expresan intencion (`copy` / `copyRow`) en vez del detalle
//`fastCopy((u32*)dest, (u32*)src, (u32)count)`.
class BitmapBlitter {
public:
    //Copia UNA fila: `cols` pixels de 32 bits.
    static inline void copyRow(const int* src, int* dest, int cols) {
        fastCopy((u32*) dest, (u32*) src, (u32) cols);
    }
    //Copia `rows` filas contiguas con strides independientes.
    //Uso: blit completo de bitmaps rectangulares (MenuComposer,
    //desktop/toolbar). WindowComposer usa `copyRow` desde su propio
    //loop porque el ancho varia por fila (shape row-cut).
    static inline void copy(const int* src, int* dest,
                            int rows, int cols,
                            int srcStride, int destStride) {
        //Fast path: buffers contiguos → un solo rep movsl en lugar de N.
        if (srcStride == cols && destStride == cols) {
            fastCopy((u32*) dest, (u32*) src, (u32)(rows * cols));
            return;
        }
        for (int i = 0; i < rows; i++) {
            fastCopy((u32*) dest, (u32*) src, (u32) cols);
            src  += srcStride;
            dest += destStride;
        }
    }

    //Blend "over" per-fila con opacity global (0-255). Fórmula (x+128)>>8 —
    //error <1/byte, evita división por 255. Extraído desde
    //WindowComposer::blendRow para reuso entre Window y Overlay layers.
    static inline void blendRow(const int* src, int* dest, int count, int opacity) {
        int a  = opacity;
        int ia = 255 - opacity;
        for (int i = 0; i < count; i++) {
            int s = src[i];
            int d = dest[i];
            int sr = (s >> 16) & 0xFF, sg = (s >> 8) & 0xFF, sb = s & 0xFF;
            int dr = (d >> 16) & 0xFF, dg = (d >> 8) & 0xFF, db = d & 0xFF;
            int rr = (sr * a + dr * ia + 128) >> 8;
            int rg = (sg * a + dg * ia + 128) >> 8;
            int rb = (sb * a + db * ia + 128) >> 8;
            dest[i] = (rr << 16) | (rg << 8) | rb;
        }
    }

    //Loop de filas para blend con strides independientes.
    static inline void blend(const int* src, int* dest,
                             int rows, int cols,
                             int srcStride, int destStride, int opacity) {
        for (int i = 0; i < rows; i++) {
            blendRow(src, dest, cols, opacity);
            src  += srcStride;
            dest += destStride;
        }
    }
};

#endif
