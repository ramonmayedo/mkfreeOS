#ifndef IVIDEOIOCTL_H
#define IVIDEOIOCTL_H
#include "../../defines/types.h"

//Argumento del ioctl VIDEO_SET_PIXEL / VIDEO_GET_PIXEL.
struct Pixel {
    u32 x;
    u32 y;
    u32 color;
};

//Comandos ioctl para VideoDeviceObject (fd de "dev/video/<name>N").
//Duplicados en userspace en library/includes/graphics.h.
enum eVideoIoctl {
    VIDEO_SET_PIXEL  = 1,   //arg = Pixel*
    VIDEO_GET_PIXEL  = 2,   //arg = Pixel* — lee color en (x,y)
    VIDEO_CLEAR      = 3,   //arg = (void*) color (u32)
    VIDEO_PAINT_AREA = 4,   //arg = VideoArea*
    VIDEO_SET_MODE   = 5,   //arg = VideoMode*
};

#endif
