#include "VideoDeviceObject.h"
#include "../../../contracts/devices/IVideoDevice.h"
#include "../../../graphics/renderer/IRenderer.h"
#include "../../../contracts/devices/VideoArea.h"

VideoDeviceObject::VideoDeviceObject(IVideoDevice* dev)
    : device(dev), renderer(dev ? dev->createRenderer() : 0) {}

VideoDeviceObject::~VideoDeviceObject() {
    if (renderer) delete renderer;
}

int VideoDeviceObject::ioctl(u32 cmd, void* arg) {
    switch (cmd) {
        case VIDEO_SET_PIXEL: {
            Pixel* p = (Pixel*) arg;
            if (!p || !renderer) return -1;
            renderer->setPixel(p->x, p->y, p->color);
            return 0;
        }
        case VIDEO_GET_PIXEL: {
            Pixel* p = (Pixel*) arg;
            if (!p || !renderer) return -1;
            p->color = renderer->getPixel(p->x, p->y);
            return 0;
        }
        case VIDEO_CLEAR: {
            if (!renderer) return -1;
            renderer->clear((u32)(u32) arg);
            return 0;
        }
        case VIDEO_PAINT_AREA: {
            VideoArea* area = (VideoArea*) arg;
            if (!area || !renderer) return -1;
            const u32* src = (const u32*) area->area
                           + area->trueLeft + area->trueTop * area->trueWidth;
            u32 pitch = area->trueWidth * 4;
            renderer->blit((u32) area->left, (u32) area->top,
                           src, (u32) area->width, (u32) area->height, pitch);
            return 0;
        }
        case VIDEO_SET_MODE: {
            VideoMode* m = (VideoMode*) arg;
            if (!m || !device) return -1;
            //setMode NO es del renderer — es del device.
            return device->setMode(*m) ? 0 : -1;
        }
    }
    return -1;
}
