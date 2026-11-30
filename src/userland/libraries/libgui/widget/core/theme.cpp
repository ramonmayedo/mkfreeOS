#include "theme.h"

Theme::Theme()
    //Paleta clasica gris — proximas iters pueden agregar factories
    //Theme::light() / Theme::dark(), pero MVP tiene solo este default.
    : windowBackground(0xBE, 0xC4, 0xCC),
      panelBackground (0xCD, 0xD2, 0xD8),
      textPrimary     (0x20, 0x20, 0x20),
      textDisabled    (0x88, 0x88, 0x88),
      borderNormal    (0x6A, 0x72, 0x80),
      focusOutline    (0x00, 0x80, 0xFF) {
    button.background         = Gcolor(0xC4, 0xCB, 0xD4);
    button.backgroundHover    = Gcolor(0xA8, 0xB4, 0xC0);
    button.backgroundPressed  = Gcolor(0x7E, 0x8F, 0xA0);
    button.backgroundDisabled = Gcolor(0xD4, 0xD8, 0xDC);
    button.text               = Gcolor(0x11, 0x11, 0x11);
    button.textDisabled       = Gcolor(0x88, 0x88, 0x88);
    button.borderWidth        = 1;
    button.radius             = 3;
    button.textMargin         = 2;
    label.text                = Gcolor(0x11, 0x11, 0x11);
    label.textDisabled        = Gcolor(0x88, 0x88, 0x88);
    label.textMargin          = 2;
    checkbox.background         = Gcolor(0xFF, 0xFF, 0xFF);
    checkbox.backgroundHover    = Gcolor(0xF0, 0xF0, 0xF0);
    checkbox.backgroundDisabled = Gcolor(0xEE, 0xEE, 0xEE);
    checkbox.indicator          = Gcolor(0x11, 0x11, 0x11);
    checkbox.indicatorDisabled  = Gcolor(0x88, 0x88, 0x88);
    checkbox.text               = Gcolor(0x11, 0x11, 0x11);
    checkbox.textDisabled       = Gcolor(0x88, 0x88, 0x88);
    checkbox.boxSize            = 12;
    checkbox.spacing            = 4;
    checkbox.textMargin         = 2;
    radio = checkbox;
    panel.background  = panelBackground;
    panel.border      = borderNormal;
    panel.borderWidth = 1;
    panel.padding     = 8;
    scrollbar.track         = Gcolor(0xC0, 0xC8, 0xD0);
    scrollbar.thumb         = Gcolor(0x88, 0x98, 0xA8);
    scrollbar.thumbHover    = Gcolor(0x6A, 0x7E, 0x94);
    scrollbar.thumbPressed  = Gcolor(0x4A, 0x60, 0x70);
    scrollbar.thumbDisabled = Gcolor(0xC0, 0xC4, 0xC8);
    scrollbar.thickness     = 14;
    scrollbar.minThumbSize  = 20;
    textEditor.background         = Gcolor(0xFF, 0xFF, 0xFF);
    textEditor.backgroundDisabled = Gcolor(0xEE, 0xEE, 0xEE);
    textEditor.border             = borderNormal;
    textEditor.borderFocused      = focusOutline;
    textEditor.text               = Gcolor(0x11, 0x11, 0x11);
    textEditor.textDisabled       = Gcolor(0x88, 0x88, 0x88);
    textEditor.placeholder        = Gcolor(0xAA, 0xAA, 0xAA);
    textEditor.cursor             = Gcolor(0x11, 0x11, 0x11);
    textEditor.selection          = Gcolor(0x99, 0xC0, 0xF0);
    textEditor.borderWidth        = 1;
    textEditor.padding            = 4;
    listView.background           = Gcolor(0xFF, 0xFF, 0xFF);
    listView.rowHover             = Gcolor(0xD8, 0xE4, 0xF0);
    listView.rowSelected          = Gcolor(0xB0, 0xC8, 0xE0);
    listView.rowSelectedFocused   = Gcolor(0x4A, 0x90, 0xD9);
    listView.text                 = Gcolor(0x11, 0x11, 0x11);
    listView.textSelected         = Gcolor(0x11, 0x11, 0x11);
    listView.rowHeight            = 22;
    listView.textPadding          = 4;
    listView.iconSizeList         = 16;
    listView.iconSizeSmallIcons   = 32;
    listView.iconSizeLargeIcons   = 16;
    listView.iconSizeTiles        = 48;
    listView.cellWidthSmall       = 80;
    listView.cellHeightSmall      = 72;
    listView.cellWidthTiles       = 160;
    listView.cellHeightTiles      = 72;
    headerView.background         = Gcolor(0xCE, 0xD3, 0xD9);
    headerView.backgroundHover    = Gcolor(0xBE, 0xC8, 0xD4);
    headerView.text               = Gcolor(0x20, 0x20, 0x20);
    headerView.separator          = Gcolor(0x8A, 0x92, 0xA0);
    headerView.height             = 22;
    headerView.textPadding        = 4;
    treeView.background           = Gcolor(0xFF, 0xFF, 0xFF);
    treeView.rowHover             = Gcolor(0xD8, 0xE4, 0xF0);
    treeView.rowSelected          = Gcolor(0xB0, 0xC8, 0xE0);
    treeView.rowSelectedFocused   = Gcolor(0x4A, 0x90, 0xD9);
    treeView.text                 = Gcolor(0x11, 0x11, 0x11);
    treeView.textSelected         = Gcolor(0x11, 0x11, 0x11);
    treeView.expander             = Gcolor(0x44, 0x55, 0x66);
    treeView.rowHeight            = 22;
    treeView.indentWidth          = 18;
    treeView.expanderSize         = 14;
    treeView.textPadding          = 4;
    treeView.iconSize             = 16;
}

//Instancia singleton compartida — init estatica al primer uso.
//Como no hay callers pre-main, no importa el orden de init estatica.
const Theme& Theme::defaultTheme() {
    static const Theme instance;
    return instance;
}
