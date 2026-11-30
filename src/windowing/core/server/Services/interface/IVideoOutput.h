#ifndef IVIDEOOUTPUT_H
#define IVIDEOOUTPUT_H
#include <basics/grect.h>

//Backend de video. El compositor solo pinta buffers a rects; el impl decide
//como llegar al hardware (VGA, VESA, framebuffer, remoto, mock para tests).
class IVideoOutput {
public:
    virtual ~IVideoOutput() {}
    virtual bool setMode(int width, int height, int bpp) = 0;
    //Vuelca al video la region `area` del buffer source. `srcStride` es el
    //ancho (px) de una fila del buffer — permite pasar tanto buffers "full"
    //(stride == area.width) como slices dentro de un framebuffer mas grande
    //(stride > area.width). El impl construye la struct low-level que espera
    //el HW (SvideoArea o equivalente).
    virtual void present(int* buffer, Grect area, int srcStride) = 0;
};

#endif
