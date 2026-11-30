#ifndef THEME_H
#define THEME_H
#include "../basics/gcolor.h"

//Paleta de colores del toolkit. Los widgets leen de aqui via
//PaintContext::theme en vez de hardcodear Gcolor(...). El ctor default
//da una paleta clasica gris; apps pueden mutar campos individuales o
//crear varios Themes (light/dark) y switchear con setTheme.
//
//Naming SEMANTICO, no descriptivo del color en si:
//   OK:  button.background, textPrimary, focusOutline
//   NO:  gray800, blue, lightGray
//Asi cuando cambies el look (dark mode, alto contraste) solo tocas los
//valores del Theme, no los widgets.
//
//Ownership: la app owna sus Themes. WidgetRoot solo guarda puntero.
//Ver widgetroot.h::setTheme.

struct ButtonStyle {
    Gcolor background;
    Gcolor backgroundHover;
    Gcolor backgroundPressed;
    Gcolor backgroundDisabled;
    Gcolor text;
    Gcolor textDisabled;
    int    borderWidth;
    int    radius;
    int    textMargin;
};

struct LabelStyle {
    Gcolor text;
    Gcolor textDisabled;
    int    textMargin;
};

struct CheckStyle {
    Gcolor background;
    Gcolor backgroundHover;
    Gcolor backgroundDisabled;
    Gcolor indicator;         //relleno del check (checkbox) o punto (radio)
    Gcolor indicatorDisabled;
    Gcolor text;
    Gcolor textDisabled;
    int    boxSize;           //lado del cuadro en px
    int    spacing;           //px entre cuadro y texto
    int    textMargin;
};

struct PanelStyle {
    Gcolor background;
    Gcolor border;
    int    borderWidth;   //grosor del borde en px; 0 = sin borde
    int    padding;       //inset del clientRect en px
};

struct ScrollBarStyle {
    Gcolor track;
    Gcolor thumb;
    Gcolor thumbHover;
    Gcolor thumbPressed;
    Gcolor thumbDisabled;
    int    thickness;       //ancho (barra V) / alto (barra H) en px
    int    minThumbSize;    //mínimo largo del thumb en px
};

struct TextEditorStyle {
    Gcolor background;
    Gcolor backgroundDisabled;
    Gcolor border;
    Gcolor borderFocused;
    Gcolor text;
    Gcolor textDisabled;
    Gcolor placeholder;
    Gcolor cursor;
    Gcolor selection;         //fondo del rango seleccionado
    int    borderWidth;
    int    padding;           //inset horizontal + vertical del texto
};

struct ListViewStyle {
    Gcolor background;
    Gcolor rowHover;
    Gcolor rowSelected;
    Gcolor rowSelectedFocused;
    Gcolor text;
    Gcolor textSelected;
    int    rowHeight;           //vmList / vmDetails: alto de fila en px
    int    textPadding;         //margen interno en px

    int    iconSizeList;        //vmList:    icono 16 px
    int    iconSizeSmallIcons;  //vmIcons:   icono 32 px
    int    iconSizeLargeIcons;  //vmDetails: icono 16 px
    int    iconSizeTiles;       //vmTiles:   icono 48 px

    int    cellWidthSmall;      //vmIcons:  celda ancho 80 px
    int    cellHeightSmall;     //vmIcons:  celda alto  72 px
    int    cellWidthTiles;      //vmTiles:  celda ancho 160 px
    int    cellHeightTiles;     //vmTiles:  celda alto   72 px
};

struct HeaderViewStyle {
    Gcolor background;
    Gcolor backgroundHover;
    Gcolor text;
    Gcolor separator;
    int    height;       //alto de la barra en px
    int    textPadding;  //margen interno del texto
};

struct TreeViewStyle {
    Gcolor background;
    Gcolor rowHover;
    Gcolor rowSelected;
    Gcolor rowSelectedFocused;
    Gcolor text;
    Gcolor textSelected;
    Gcolor expander;
    int    rowHeight;      //altura de fila en px
    int    indentWidth;    //sangría por nivel en px
    int    expanderSize;   //lado del cuadrado que contiene el triángulo en px
    int    textPadding;    //margen entre expander/icono y texto en px
    int    iconSize;       //lado del icono en px (0 = sin espacio reservado)
};

class Theme {
public:
    Theme();

    //Instancia singleton compartida. WidgetRoot cae en esta cuando el
    //app no llamo setTheme(). Const & — nadie muta el default.
    static const Theme& defaultTheme();

    //Backgrounds
    Gcolor windowBackground;   //area cliente de una ventana (root)
    Gcolor panelBackground;    //Panel widget default

    //Texto compartido
    Gcolor textPrimary;        //texto normal
    Gcolor textDisabled;       //widget con enabled == false

    //Bordes / separadores
    Gcolor borderNormal;

    //Foco (widgets focusable dibujan un outline con este color)
    Gcolor focusOutline;

    //Estilos por widget
    ButtonStyle    button;
    LabelStyle     label;
    CheckStyle     checkbox;
    CheckStyle     radio;
    PanelStyle     panel;
    ScrollBarStyle  scrollbar;
    TextEditorStyle textEditor;
    ListViewStyle   listView;
    HeaderViewStyle headerView;
    TreeViewStyle   treeView;
};

#endif
