#ifndef IDECORATIONTHEME_H
#define IDECORATIONTHEME_H

class GgraphicsBitmap;
class Gfont;
class IDecorationMetrics;

//Aspecto visual de la decoración: colores, fuentes, bitmaps de botones e icono.
//El renderer pregunta aquí; el tema decide cómo se construyó cada recurso.
class IDecorationTheme {
public:
    virtual ~IDecorationTheme() {}

    //Getter de las métricas. Un tema tipicamente hereda de IDecorationMetrics
    //y devuelve `this`; permite que consumidores como Composer reciban un
    //solo `IDecorationTheme*` y obtengan las metrics sin cast.
    virtual IDecorationMetrics* metrics() = 0;

    virtual int titleGradientStart() const = 0;
    virtual int titleGradientEnd()   const = 0;
    virtual int titleTextColor()     const = 0;
    virtual int buttonBackground()   const = 0;

    //Botones server-owned. Los punteros son válidos mientras viva el tema.
    virtual GgraphicsBitmap* closeButton()    = 0;
    virtual GgraphicsBitmap* maximizeButton() = 0;
    virtual GgraphicsBitmap* minimizeButton() = 0;
    virtual GgraphicsBitmap* restoreButton()  = 0;

    virtual Gfont* titleFont() = 0;

    //Cache de iconos por path. El tema es dueño de los bitmaps.
    virtual GgraphicsBitmap* getIcon(const char* path) = 0;
};

#endif
