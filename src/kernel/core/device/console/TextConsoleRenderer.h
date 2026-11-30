#ifndef TEXTCONSOLERENDERER_H
#define TEXTCONSOLERENDERER_H
#include "../../../defines/types.h"

class IVideoDevice;

//Renderer de texto sobre un framebuffer. Mantiene cursor (x,y) y font metrics
//(8x16 por ahora, hardcoded — cuando exista carga de fonts, se leera de aqui).
//No es dueno del video: cada operacion recibe el IVideoDevice* activo (tipico:
//core.videoManager.getPrimary()). Asi el mismo renderer puede pintar en varios
//devices si aparecen (multi-monitor consola-log).
//
//Ventana de texto: putc/scroll/gotoXY trabajan en coordenadas *absolutas* pero
//respetando el rectangulo activo (winLeft..winRight, winTop..winBottom).
//setWindow guarda el rectangulo; getX/getY devuelven la posicion **relativa**
//a la ventana (semantica DOS). La ventana default cubre toda la pantalla y se
//reinicializa en el primer putc (cuando conocemos width/height reales).
class TextConsoleRenderer {
public:
    TextConsoleRenderer();
    void initialize();

    void putc     (IVideoDevice* video, char c, u32 fg, u32 bg);
    void clear    (IVideoDevice* video);              //clear del framebuffer completo (mantiene compat con Console::append kernel-side).
    void scroll   (IVideoDevice* video, int lines);   //scroll respetando la ventana activa.

    //Color: fg/bg independientes para textcolor/textbackground.
    void setColor (u32 fg, u32 bg);
    void setFg    (u32 fg) { curFg = fg; }
    void setBg    (u32 bg) { curBg = bg; }
    u32  getFg    () const { return curFg; }
    u32  getBg    () const { return curBg; }

    //Cursor. gotoXY y getX/getY son *relativos a la ventana activa*.
    void gotoXY   (u32 x, u32 y);
    u32  getX     () const { return cursorX - winLeft; }
    u32  getY     () const { return cursorY - winTop;  }

    //Ventana de texto (DOS window()). Coordenadas absolutas, inclusivas.
    void setWindow(IVideoDevice* video, u32 l, u32 t, u32 r, u32 b);
    void clearWindow(IVideoDevice* video);            //clrscr — llena la ventana con curBg y reposiciona cursor en (winLeft, winTop).
    void clearEOL  (IVideoDevice* video);             //desde cursorX hasta winRight en la fila actual.
    void delLine   (IVideoDevice* video);             //borra la fila del cursor y sube las filas por debajo (dentro de la ventana).
    void insLine   (IVideoDevice* video);             //inserta fila en blanco en el cursor y baja las filas dentro de la ventana.

    //Cursor visible. Por ahora solo guarda estado (pintado real: futura tarea).
    void setCursorType(u8 t) { cursorType = t; }

    //Puntero al glyph data (16 bytes/glyph, layout compatible con font asm).
    //Se inyecta post-construccion — TextConsoleRenderer no conoce el simbolo.
    void setFont(u8* font) { this->font = font; }

private:
    u32 cursorX;
    u32 cursorY;
    u32 fontWidth;
    u32 fontHeight;
    u32 curFg;
    u32 curBg;
    u8* font;
    //Ventana activa (col/row absolutas, ambas inclusivas). winRight/winBottom
    //== 0 = "no inicializada"; el primer putc con video valido las llena con
    //cols-1/rows-1 para cubrir toda la pantalla.
    u32 winLeft, winTop, winRight, winBottom;
    u8  cursorType;

    void ensureWindow(IVideoDevice* video);
    void drawGlyph  (IVideoDevice* video, u32 px, u32 py, char c, u32 fg, u32 bg);
    void fillRect   (IVideoDevice* video, u32 cx0, u32 cy0, u32 cx1, u32 cy1, u32 color);
    void scrollWindowUp  (IVideoDevice* video, u32 fromRow);   //filas fromRow..winBottom suben; ultima queda en blanco.
    void scrollWindowDown(IVideoDevice* video, u32 fromRow);
};

#endif
