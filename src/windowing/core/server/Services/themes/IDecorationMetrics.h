#ifndef IDECORATIONMETRICS_H
#define IDECORATIONMETRICS_H
#include <basics/gsize.h>
#include <basics/gpadding.h>

//Geometría de los botones del title bar. Separa deliberadamente tres capas:
//   hitSize        -> interacción (área clicable)
//   drawSize       -> render visual (bitmap, dibujado centrado en el hit rect)
//   clusterPadding -> layout del contenedor (padding del cluster dentro del title bar)
//   spacing        -> gap horizontal entre hit rects contiguos
//El renderer deriva posiciones a partir de estos valores — no lee anchos
//pre-calculados como en el diseño anterior.
struct DecorationButtonMetrics {
    Gsize    hitSize;
    Gsize    drawSize;
    Gpadding clusterPadding;
    int      spacing;
};

//Geometría de la barra de título.
struct DecorationTitleMetrics {
    int height;
    int borderRadius;   //radio de las esquinas superiores (0 = cuadradas)
};

//Geometría del texto del título dentro de la barra.
struct DecorationTextMetrics {
    int left;         //x del texto
    int rightMargin;  //ancho texto = frameWidth - rightMargin
};

//Geometría del icono de aplicación.
struct DecorationIconMetrics {
    int x;            //margen izquierdo del icono
};

//Métricas de layout de la decoración. Separado del tema visual para poder
//combinar apariencias y geometrías independientemente.
class IDecorationMetrics {
public:
    virtual ~IDecorationMetrics() {}
    virtual DecorationButtonMetrics buttons() const = 0;
    virtual DecorationTitleMetrics  title()   const = 0;
    virtual DecorationTextMetrics   text()    const = 0;
    virtual DecorationIconMetrics   icon()    const = 0;

    //Extensiones que la decoracion agrega alrededor del client area para
    //producir la ventana total en pantalla. Fuente unica: el server usa
    //esto (no `title().height`) para calcular screenRect en createWindow y
    //para reportar dims cliente en resize. Un tema con solo titulo devuelve
    //{ left:0, top:titleH, right:0, bottom:0 }. Un tema con bordes o
    //shadow anaria los otros lados sin tocar el server.
    virtual Gpadding contentInsets() const = 0;
};

#endif
