#include "DesktopService.h"
#include "Desktop.h"
#include "../../Composer/Composer.h"

DesktopService::DesktopService(Desktop* d, Composer* c)
    : _desktop(d), _composer(c) {}

void DesktopService::setWallpaper(const char* path) {
    if (!_desktop || !path) return;
    _desktop->loadWallpaper(path);
    if (_composer) _composer->invalidateRegion(_desktop->drawRect);
}
