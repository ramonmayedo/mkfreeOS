#include <GClient/GClient.h>
#include <widget/window/gwindowwidget.h>
#include <widget/scrollview/gscrollview.h>
#include <widget/button/gbutton.h>
#include <widget/label/glabel.h>
#include <widget/panel/gpanel.h>
#include <basics/font.h>

int main(int argc, char* argv[]) {
    GClient client;
    Gfont* font = new Gfont();

    GWindowWidget window(50, 50, 340, 300);
    window.setTitle("Scroll Test");
    window.setIconPath("a/not.png");

    //Convencion nueva: los 340x300 son client area. Widget del alto completo.
    GScrollView* scroll = new GScrollView(0, 0, 340, 300);

    GPanel* content = new GPanel(0, 0, 300, 600);

    const char* labels[] = {
        "Elemento 1","Elemento 2","Elemento 3","Elemento 4",
        "Elemento 5","Elemento 6","Elemento 7"
    };
    const char* btns[] = {
        "Boton 1","Boton 2","Boton 3","Boton 4",
        "Boton 5","Boton 6","Boton 7"
    };
    for (int i = 0; i < 7; i++) {
        int y = i * 80 + 10;
        GLabel*  lbl = new GLabel (10, y,      280, 24, labels[i]);
        GButton* btn = new GButton(10, y + 30, 120, 32, btns[i]);
        lbl->setFont(font);
        btn->setFont(font);
        content->addChild(lbl);
        content->addChild(btn);
    }

    scroll->setContent(content);
    window.addChild(scroll);

    window.attach(&client);
    window.show();
    window.run();
    return 0;
}
