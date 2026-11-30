#ifndef ISERVERWINDOWDECORATION_H
#define ISERVERWINDOWDECORATION_H

//Info minima que DecorationRenderer necesita para pintar/hit-test la
//decoracion de una ventana. Cualquier clase que implemente esta interfaz
//puede tener decoracion pintada por el compositor — no solo Window.
//Habilita reutilizar el renderer con popups, ventanas del compositor,
//ventanas del escritorio/login, etc.
class IServerWindowDecoration {
public:
    virtual ~IServerWindowDecoration() {}
    virtual int         frameWidth()  const = 0;   //ancho de la ventana (px)
    virtual const char* title()       const = 0;
    virtual const char* icon()        const = 0;
    virtual bool        isMaximized() const = 0;   //cambia el icono max<->restore
    virtual bool        hasTitleBar() const = 0;
};

#endif
