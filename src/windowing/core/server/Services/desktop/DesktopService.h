#ifndef DESKTOPSERVICE_H
#define DESKTOPSERVICE_H

class Desktop;
class Composer;

//Capa de aplicacion para el desktop. Punto unico de entrada para cambios
//semanticos (wallpaper, iconos, tema). Coordina Desktop + Composer —
//los callers (shell, panel config, API remota) NUNCA tocan Desktop
//directamente.
class DesktopService {
public:
    DesktopService(Desktop* desktop, Composer* composer);
    //Reemplaza el wallpaper del desktop. Repinta la superficie e invalida
    //su drawRect para que el compositor lo recomponga en el proximo frame.
    void setWallpaper(const char* path);
    //TODO: addIcon(path, position), removeIcon(iconId), setTheme(theme)
    //      cuando el desktop tenga esos features.
private:
    Desktop*  _desktop;
    Composer* _composer;
};

#endif
