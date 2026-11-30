#ifndef GRAPHICS_H
#define GRAPHICS_H
#include "syscall.h"   //trae #define u32 unsigned int

//Espejo userspace de los tipos/enums que cruzan la frontera ioctl con el
//dispositivo video (kernel/contracts/devices/IVideoIoctl.h). Sólo se exponen
//los ioctls con callers vivos en userspace; VIDEO_SET_PIXEL=1, VIDEO_GET_PIXEL=2,
//VIDEO_CLEAR=3 quedan reservados numéricamente en el kernel — no expuestos
//aquí hasta que aparezca un userspace que los necesite.
enum eVideoIoctl {
    VIDEO_PAINT_AREA = 4,
    VIDEO_SET_MODE   = 5
};

struct VideoMode {
    u32 width;
    u32 height;
    u32 bpp;
    u32 refreshHz;
};

//Espejo de kernel/contracts/devices/VideoArea.h — usado con VIDEO_PAINT_AREA.
struct SvideoArea {
    int *area;
    int left;
    int top;
    int height;
    int width;
    int trueLeft, trueTop, trueHeight, trueWidth;
};

#endif
