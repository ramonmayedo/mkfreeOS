#include "ToolApp.h"
#include "../WindowServer.h"
#include <stdio.h>

ToolButton::ToolButton(Grect rect, GgraphicsBitmap *abitmap) : Grect(rect) {
    onPressDown = 0;
    bitmap = abitmap;
}

void ToolApp::paintButton(ToolButton* button, bool selected) {
    int color;
    if (selected) color = 0x00656565;
    else color = 0x00cacaca;
    canvas->drawRect(*(Grect*) button, color);
    if (button->bitmap)
        canvas->drawBitmapAlpha(button->bitmap, button->bitmapRect, 0, 0);
    parent->refreshRect(*(Grect*) button);
}

ToolApp::ToolApp(Frame* frame, Grect rect) : Grect(rect) {
    canvas = frame->painter;
    parent = frame;
    int height = rect.height();
    buttonLeft = Grect(0, 0, 20, height);
    buttonRight = Grect(0, 0, 20, height);
    buttonRight.alignRight(rect);
    maxToolVisible = ((rect.width() - 42) / 25);
    toolButtonRect = Grect(0, 0, maxToolVisible * 25, height);
    toolButtonRect.alignCenterHorizontal(rect);
    indexPaint = 0;
    bottonSelected = 0;
    _hovered = 0;
}

ToolButton *ToolApp::hitTestButton(Gpoint point) {
    for (int i = 0; i < indexPaint; i++) {
        ToolButton *b = buttons.getItem(i);
        if (b->contains(point)) return b;
    }
    return 0;
}

void ToolApp::paintButtonDefault(ToolButton *button) {
    paintButton(button, button == bottonSelected);
}

void ToolApp::setHovered(ToolButton *b) {
    if (b == _hovered) return;
    ToolButton *old = _hovered;
    _hovered = b;
    //Repintamos el viejo a su color natural (selected o normal).
    if (old) paintButtonDefault(old);
    //Y el nuevo con color de hover — salvo que coincida con el seleccionado,
    //en cuyo caso mantiene el look de selected (más oscuro que hover).
    if (b && b != bottonSelected) {
        canvas->drawRect(*(Grect*) b, 0x00a8a8a8);
        if (b->bitmap)
            canvas->drawBitmapAlpha(b->bitmap, b->bitmapRect, 0, 0);
        parent->refreshRect(*(Grect*) b);
    } else if (b) {
        //Coincide con el selected: reafirma color selected (no visual change,
        //pero mantiene invariante).
        paintButton(b, true);
    }
}

void ToolApp::addToolButton(ToolButton *button) {
    buttons.add(button);
    repaintButton(button);
    if (indexPaint < maxToolVisible)
        indexPaint++;
}

void ToolApp::repaint() {
    //canvas->drawRect(buttonLeft, 0x00fd5913);
    //canvas->drawRect(buttonRight, 0x00fd5913);
}

void ToolApp::repaintButton(ToolButton *button) {
    int index = buttons.indexOf(button);
    button->alignCenterVertical(toolButtonRect);
    button->move(toolButtonRect.x() + index * 25, 0);
    if (button->bitmap) {
        button->bitmapRect = Grect(0, 0, button->bitmap->width(), button->bitmap->height());
        button->bitmapRect.alignCenter(*button);
    }
    if (index >= maxToolVisible) return;
    if (!bottonSelected)
        bottonSelected = button;
    paintButton(button, true);
}

void ToolApp::onClickDown(Gpoint point) {
    ToolButton *toolButton;
    for (int i = 0; i < indexPaint; i++) {
        toolButton = buttons.getItem(i);
        if (toolButton->contains(point)) {
            if (toolButton != bottonSelected) {
                paintButton(toolButton, true);
                if (bottonSelected)
                    paintButton(bottonSelected, false);
                bottonSelected = toolButton;
            }
            if (bottonSelected->onPressDown)
                bottonSelected->onPressDown(bottonSelected);
            return;
        }
    }
}

void ToolApp::selectButton(int bid) {
    ToolButton *toolButton;
    for (int i = 0; i < indexPaint; i++) {
        toolButton = buttons.getItem(i);
        if (toolButton->bid == bid) {
            paintButton(toolButton, true);
            if (bottonSelected)
                paintButton(bottonSelected, false);
            bottonSelected = toolButton;
            return;
        }
    }
}

void ToolApp::deleteButton(int bid) {
    ToolButton *toolButton;
    for (int i = 0; i < buttons.count(); i++) {
        toolButton = buttons.getItem(i);
        if (toolButton->bid == bid) {
            buttons.remove(toolButton);
            bottonSelected = 0;
            if (_hovered == toolButton) _hovered = 0;
            repaintAll();
            delete(toolButton);
            return;
        }
    }
}

void ToolApp::deselectButton() {
    if (bottonSelected) {
        paintButton(bottonSelected, false);
        bottonSelected = 0;
    }
}

void ToolApp::repaintAll() {
    if (buttons.count() > maxToolVisible)
        indexPaint = maxToolVisible;
    else
        indexPaint = buttons.count();
    canvas->drawRect(toolButtonRect, 0x00c0c0c0);
    ToolButton *toolButton;
    for (int i = 0; i < indexPaint; i++) {
        toolButton = buttons.getItem(i);
        toolButton->alignCenterVertical(toolButtonRect);
        toolButton->setx(toolButtonRect.x() + i * 25);
        if (toolButton->bitmap) {
            toolButton->bitmapRect = Grect(0, 0, toolButton->bitmap->width(), toolButton->bitmap->height());
            toolButton->bitmapRect.alignCenter(*toolButton);
            canvas->drawBitmapAlpha(toolButton->bitmap, toolButton->bitmapRect, 0, 0);
        }
    }
    parent->refreshRect(toolButtonRect);
}

ToolApp::~ToolApp() {
}

ToolButton::~ToolButton() {
}
