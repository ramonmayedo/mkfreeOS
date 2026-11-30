#ifndef STDIO_CONVERT_H
#define STDIO_CONVERT_H

//Motor de conversion entero->string usado exclusivamente por print.cc para
//%d/%i/%u/%x/%X/%h/%p. Header privado a stdio/ — no visible desde el include
//path publico (-I includes del makefile no alcanza esta ruta).
//
//Retorno: numero de caracteres escritos, sin incluir el NUL terminador
//(convencion strlen). Suficiente para que el caller haga *out += n si lo
//necesita, aunque print.cc simplemente pasa el buffer a print_str.

int intToChar    (int num, char *string, unsigned base, unsigned width);
int IntToStrChar (int num, char *string);
int IntToHexChar (int num, char *string, unsigned width);
int UIntToStrChar(unsigned int num, char *string);

#endif
