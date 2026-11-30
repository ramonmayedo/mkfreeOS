#ifndef TEXTCELL_H
#define TEXTCELL_H

//Celda de un grid de texto: caracter + colores. Genericos — no atados a
//terminal, editor, ni consola. Cualquier consumer de text/ los usa.
struct TextCell {
    char ch;
    int  fg;
    int  bg;
};

#endif
