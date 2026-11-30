#ifndef IWINDOWSHAPE_H
#define IWINDOWSHAPE_H

//Span visible en una fila: pixeles a cortar por izquierda y derecha.
struct ShapeRow { int left; int right; };

//Forma geometrica de una ventana. El compositor consulta `contains` por
//pixel para decidir si escribe o skipea (deja pasar el fondo).
//Coords locales al drawRect de la ventana: (0..width-1, 0..height-1).
//width/height se pasan como argumento en cada llamada para que la misma
//shape pueda servir a ventanas de dims distintas.
class IWindowShape {
public:
    virtual ~IWindowShape() {}
    //Semantica per-pixel — API canonica; fallback para formas exoticas.
    virtual bool contains(int x, int y, int width, int height) const = 0;
    //Fast path per-fila: cuantos pixels cortar por lado en la fila y.
    //Default 0 = fila entera visible (shape rectangular).
    virtual int  rowLeftCut (int y, int width, int height) const { return 0; }
    virtual int  rowRightCut(int y, int width, int height) const { return 0; }
    //Precalcula la tabla ShapeRow[height] para las dims dadas.
    //Cache interno: si dims no cambian no hace nada.
    virtual void            precompute(int width, int height) = 0;
    virtual const ShapeRow* rows()     const                  = 0;
};

#endif
