#ifndef DESKTOP_H
#define DESKTOP_H
#include "../windows/Window.h"

class Desktop : public Frame {
public:
    Desktop(Grect rect);
    //Pinta el PNG `path` sobre el canvas del desktop. NO invalida damage —
    //el caller (DesktopService) decide cuando marcarlo.
    void loadWallpaper(const char* path);
    ~Desktop();
private:

};

#endif
