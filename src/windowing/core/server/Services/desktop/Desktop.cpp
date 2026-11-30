#include "Desktop.h"
#include <basics/png.h>

Desktop::Desktop(Grect rect) : Frame(rect) {
    frameType = ftDesktop;
    //Wallpaper default — el shell / DesktopService puede cambiarlo despues
    //via `setWallpaper(path)`.
    loadWallpaper("a/kernel/uses/aquablue.png");
}

void Desktop::loadWallpaper(const char* path) {
    if (!path) return;
    GgraphicsBitmap* pngBack = Gpng().loadPNG((char*) path);
    if (pngBack)
        painter->drawBitmap(pngBack, Grect(0, 0, pngBack->width(), pngBack->height()), 0, 0);
}

Desktop::~Desktop() {
}
