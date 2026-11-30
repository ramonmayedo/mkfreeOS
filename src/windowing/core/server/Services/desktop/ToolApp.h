#ifndef TOOLAPP_H
#define TOOLAPP_H
#include "../windows/Window.h"
#include <basics/list.h>
#include <basics/gbitmap.h>

class ToolButton;
typedef void (eventToolOnClick) (ToolButton *sender);

class ToolButton : public Grect {
public:
    ToolButton(Grect rect, GgraphicsBitmap *abitmap);
    ~ToolButton();
    int bid;
    GgraphicsBitmap *bitmap;
    Grect bitmapRect;
    eventToolOnClick *onPressDown;
private:
    bool selected;
   
};

class ToolApp: public Grect{
public:
    ToolApp(Frame *frame, Grect rect);
    void addToolButton(ToolButton *button);
    void deleteButton(int bid);
    void repaint();
    void onClickDown(Gpoint point);
    void deselectButton();
    void selectButton(int bid);
    void paintButton(ToolButton *button, bool selected);
    ToolButton *bottonSelected;

    //Hit-test contra los botones VISIBLES (<= indexPaint). Coord local del toolApp.
    //Devuelve 0 si el punto no cae sobre ninguno.
    ToolButton *hitTestButton(Gpoint point);
    //Marca `b` como hovered, repintando el anterior a su color por-defecto y
    //el nuevo con color de hover (si no es el mismo que bottonSelected).
    //Pasar 0 para limpiar el hover.
    void setHovered(ToolButton *b);
    ToolButton *hovered() const { return _hovered; }
    ~ToolApp();
private:
    Clist<ToolButton*> buttons;
    GcanvasPainter *canvas;
    Frame *parent;
    Grect buttonLeft, buttonRight, toolButtonRect;
    ToolButton *_hovered;
    void repaintButton(ToolButton *button);
    void repaintAll();
    //Color por-defecto para `button` según su estado (selected vs no).
    void paintButtonDefault(ToolButton *button);
    int indexPaint, maxToolVisible;
};

#endif

