#ifndef PRETTYJSON_H
#define PRETTYJSON_H

//Pretty-printer JSON — imprime `buf` (buffer JSON) al stdout con
//indentacion + colores ANSI. Keys en cian, strings en verde,
//numeros/literales en amarillo. `len` = bytes validos (no requiere NUL).
//
//Uso tipico:
//   int fd = open("proc/", O_RDONLY);
//   char* buf; int len = readAll(fd, &buf);
//   prettyJson(buf, len);
void prettyJson(const char* buf, int len);

//Skip whitespace en `buf[i..len)`. Devuelve indice del proximo char
//non-whitespace, o `len` si no hay mas. Util para deteccion "empieza
//por '{' o '['?" antes de decidir si formatear como JSON.
int prettyJsonSkipWs(const char* buf, int i, int len);

#endif
