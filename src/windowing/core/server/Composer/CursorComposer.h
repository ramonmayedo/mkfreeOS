#ifndef CURSORCOMPOSER_H
#define CURSORCOMPOSER_H

#include "../Services/interface/IInputContext.h"
#include "../Services/interface/ICursorManager.h"
#include "Cursor.h"
#include <basics/grect.h>

class ICursorTheme;

//Snapshot descriptivo del estado del cursor. La política de damage vive
//en el compositor — este struct es puramente el "dónde y qué" del
//sprite en un instante.
struct CursorState {
    Grect    rect;    //rect del sprite en pantalla
    Gcursor* cursor;  //sprite activo (fuente para el blend)
};

//Capa del cursor. Owna SOLO estado del cursor (posicion, sprite, hotspot,
//tipo activo) — no lleva damage-tracking (ni `_dirty`, ni "ultimo rect").
//El pipeline de composición decide cuándo y qué invalidar consultando
//`snapshot()`.
//
//Threading: todas las mutaciones + reads (moveCursor, setCursor, snapshot,
//cursorPosition) corren bajo g_stateMutex del server (dispatcher + render).
//No hay lock interno — el mutex global ya serializa.
class CursorComposer : public IInputContext, public ICursorManager {
public:
    CursorComposer(ICursorTheme* theme);
    ~CursorComposer();

    //IInputContext
    void   moveCursor(int dx, int dy) override;
    Gpoint cursorPosition() override;

    //ICursorManager
    void   setCursor(eCursorType t) override;

    //Llamado por Composer::changeResolution para clamping.
    void   setBounds(int screenWidth, int screenHeight);

    //Snapshot atomico: captura rect + puntero al sprite actual.
    //NO compara con nada, NO limpia flags. El caller (composer) decide
    //qué hacer con el snapshot (push damage, reblit, etc.).
    CursorState snapshot();

    //Blend del sprite `state.cursor` en `state.rect` sobre `dest` (back
    //buffer del composer), clipeado al `damageRect`. Per-pixel alpha.
    //No lee estado interno — todo viene del `state` pasado.
    void        blend(int* dest, int destStride,
                      const Grect& damageRect, const CursorState& state);

private:
    ICursorTheme* _theme;         //ref no owned (WindowServer owna el tema)
    Gcursor*      _cursor;        //cache del activo
    eCursorType   _type;
    int           _dx, _dy;       //acumuladores del mouse thread
    int           _posY;          //dy invertido (screenH - dy)
    Gpoint        _curPoint;
    int           _screenW, _screenH;
};

#endif
