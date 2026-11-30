#ifndef MENU_H
#define MENU_H
#include "../Frame.h"
#include <basics/list.h>
#include <basics/font.h>
#include <basics/gbitmap.h>

enum eTypeMenuItem {
    tmSeparator, tmItem
};


typedef void (eventOnClickItem) (Frame* sender);

class MenuItem : public Grect {
public:
    MenuItem(Grect rect, string &caption, int id);
    MenuItem(string caption, int id);
    string strCaption;
    eTypeMenuItem typeMenuItem;
    GgraphicsBitmap *bitmap;
    Grect bitmapRect;
    int mid;
    eventOnClickItem *onClickItem;
    ~MenuItem();
};

class Menu : public Frame {
public:
    Menu(Grect rect, Frame *aparent);
    void addItem(string str,int subid, eTypeMenuItem typeMenuItem);
    void addItem(MenuItem *menuItem);
    void repaint();
    void onMouseMove(Gpoint &point);
    void onClickDown(Gpoint &point);
    int width;
    int height;
    Gcolor bkColor;
    ~Menu();
private:
    int mid;
    Clist<MenuItem*> *subItems;
    Gfont *font;
    int itemindex;
    void getSize();
    Frame *parent;
};

#endif

