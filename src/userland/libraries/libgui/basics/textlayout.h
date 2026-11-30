#ifndef TEXTLAYOUT_H
#define TEXTLAYOUT_H
#include "font.h"
#include "grect.h"
#include "gsize.h"
#include "gcolor.h"

class GcanvasPainter;

//Utilidades de medición y renderizado de texto compartidas por Label, Button
//y cualquier widget futuro con texto. Sin dependencias de widget/.
struct TextLayout {
    //Tamaño en píxeles del texto solo (sin padding).
    static Gsize textSize(const Gfont* font, const char* text);

    //Tamaño preferido incluyendo padding simétrico en los cuatro lados.
    //wordWrap=false: availWidth ignorado, devuelve ancho natural del texto.
    //wordWrap=true:  availWidth es el ancho total del widget (incluye padding);
    //                devuelve la altura necesaria para ese ancho.
    static Gsize measure(const Gfont* font, const char* text,
                         int availWidth, bool wordWrap, int padding);

    //Renderiza texto en rect con margin interior.
    //wordWrap=false: una sola línea centrada según alignment.
    //wordWrap=true:  word-break con soporte de \n, una llamada drawText por línea.
    static void draw(GcanvasPainter* canvas, Grect rect, int margin,
                     const Gfont* font, const char* text,
                     Gcolor color, int alignment, bool wordWrap);
};

#endif
