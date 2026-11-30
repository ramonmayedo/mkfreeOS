#ifndef IMAGERENDERER_H
#define IMAGERENDERER_H
#include "../core/paintcontext.h"

class GImage;

class ImageRenderer {
public:
    static void paint(PaintContext& ctx, const GImage& img);
};

#endif
