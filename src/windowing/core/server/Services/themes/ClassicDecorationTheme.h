#ifndef CLASSICDECORATIONTHEME_H
#define CLASSICDECORATIONTHEME_H
#include "IDecorationTheme.h"
#include "IDecorationMetrics.h"
#include <basics/list.h>

class GgraphicsBitmap;
class Gfont;

//Tema Windows-classic: gradiente gris, botones Marlett, icono PNG.
//Implementa tanto el aspecto (IDecorationTheme) como la geometría
//(IDecorationMetrics) del estilo clásico actual.
class ClassicDecorationTheme : public IDecorationTheme, public IDecorationMetrics {
public:
    ClassicDecorationTheme();
    ~ClassicDecorationTheme();

    //IDecorationTheme::metrics() — retorna `this` gracias a la MI con
    //IDecorationMetrics. Permite a Composer recibir un solo puntero.
    IDecorationMetrics* metrics() override { return this; }

    //IDecorationMetrics
    //hit 22×22, draw 20×20 (centrado). Cluster con padding L=6 (para
    //preservar el ancho 80 del toolBg viejo: 3*22 + 6 + 8 = 80), top=1,
    //right=8, bottom=1. spacing=0 (botones pegados).
    DecorationButtonMetrics buttons() const override {
        return { Gsize(22, 22), Gsize(20, 20), Gpadding(6, 1, 8, 1), 0 };
    }
    DecorationTitleMetrics  title()   const override { return { 24, 6 };  }
    DecorationTextMetrics   text()    const override { return { 24, 60 }; }
    DecorationIconMetrics   icon()    const override { return { 5 };      }

    //Solo agregamos titulo arriba — sin bordes laterales ni sombra.
    Gpadding contentInsets() const override { return Gpadding(0, 24, 0, 0); }

    //IDecorationTheme — colores
    int titleGradientStart() const override { return 0x00545454; }
    int titleGradientEnd()   const override { return 0x00FFFFFF; }
    int titleTextColor()     const override { return 0x00000000; }
    int buttonBackground()   const override { return 0x00c7c7c7; }

    //IDecorationTheme — botones
    GgraphicsBitmap* closeButton()    override { return _btnClose;   }
    GgraphicsBitmap* maximizeButton() override { return _btnMax;     }
    GgraphicsBitmap* minimizeButton() override { return _btnMin;     }
    GgraphicsBitmap* restoreButton()  override { return _btnRestore; }

    //IDecorationTheme — fuente y cache de iconos
    Gfont*           titleFont()              override { return _titleFont; }
    GgraphicsBitmap* getIcon(const char* path) override;

private:
    Gfont*           _titleFont;
    Gfont*           _iconFont;    //fuente Marlett para glifos de los botones
    GgraphicsBitmap* _btnClose;
    GgraphicsBitmap* _btnMax;
    GgraphicsBitmap* _btnMin;
    GgraphicsBitmap* _btnRestore;

    GgraphicsBitmap* createButtonBitmap(char glyph, int fg);

    struct IconEntry { const char* path; GgraphicsBitmap* bitmap; };
    Clist<IconEntry*> _iconCache;
};

#endif
