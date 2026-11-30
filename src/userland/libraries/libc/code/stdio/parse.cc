/*Copyright (C) 2019  Ramón Mayedo Morales (mkfreeos@gmail.com)

This program is free software: you can redistribute it and/or modify
it under the terms of the GNU General Public License as published by
the Free Software Foundation, either version 3 of the License, or
(at your option) any later version.

This program is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU General Public License for more details.

You should have received a copy of the GNU General Public License
along with this program.  If not, see <http://www.gnu.org/licenses/>
*/

//Primitivas de parsing consumidas por scanf.cc. Todas operan por caracter
//via fgetc/ungetc — no requieren conocer el buffering del FILE.
#include "../../includes/stdio.h"
#include "../../includes/conio.h"

static inline int is_space(int c) {
    return c == ' ' || c == '\t' || c == CAR_JMPLINE || c == CAR_RETCURSOR;
}

//Consume whitespace del stream. Deja el primer no-whitespace en el stream
//(usando ungetc). Retorna el primer no-whitespace o EOF.
int skip_spaces(FILE *stream) {
    int c;
    while ((c = fgetc(stream)) != EOF && is_space(c)) { /* discard */ }
    if (c != EOF) ungetc(c, stream);
    return c;
}

//Extrae un token no-whitespace en dst (max = tamaño buffer, incluye NUL).
//El separador que corta el token vuelve al stream via ungetc. Retorna
//cuantos caracteres se leyeron (>= 0), o EOF si no habia nada por leer.
int extract_token(char *dst, int max, FILE *stream) {
    skip_spaces(stream);
    int c, n = 0;
    while ((c = fgetc(stream)) != EOF && !is_space(c)) {
        if (n < max - 1) dst[n++] = (char) c;   //silenciosamente trunca
    }
    if (c != EOF) ungetc(c, stream);
    dst[n] = 0;
    if (n == 0 && c == EOF) return EOF;
    return n;
}

//Helper interno: detecta y consume prefijo 0x/0 si base es 0 (autodetect) o
//tolera "0x" si base es 16 explicita. Devuelve la base efectiva.
static int detect_base(const char **sp, int base) {
    const char *s = *sp;
    if (base == 0) {
        if (s[0] == '0' && (s[1] == 'x' || s[1] == 'X')) { *sp = s + 2; return 16; }
        if (s[0] == '0' && s[1] != 0)                    { *sp = s + 1; return 8;  }
        return 10;
    }
    if (base == 16 && s[0] == '0' && (s[1] == 'x' || s[1] == 'X')) *sp = s + 2;
    return base;
}

//Helper interno: parsea digitos en la base dada, acumulando unsigned para
//evitar overflow con valores grandes tipo 0xFFFFFFFF.
static unsigned int parse_digits(const char **sp, int base) {
    unsigned int val = 0;
    unsigned int b = (unsigned int) base;
    const char *s = *sp;
    while (*s) {
        unsigned int d;
        if      (*s >= '0' && *s <= '9') d = *s - '0';
        else if (*s >= 'a' && *s <= 'f') d = *s - 'a' + 10;
        else if (*s >= 'A' && *s <= 'F') d = *s - 'A' + 10;
        else break;
        if (d >= b) break;
        val = val * b + d;
        s++;
    }
    *sp = s;
    return val;
}

//atoi con base explicita. base=0 autodetecta: "0x…" → 16, "0…" → 8, resto → 10.
int atoi_base(const char *s, int base) {
    int sign = 1;
    if (*s == '-') { sign = -1; s++; }
    else if (*s == '+')          s++;
    base = detect_base(&s, base);
    unsigned int val = parse_digits(&s, base);
    //Cast final: para signed preserva bit-pattern; para negativos usa -val (unsigned).
    return (int)(sign < 0 ? 0u - val : val);
}

//Variante unsigned: no acepta signo negativo, preserva bit-pattern completo.
//Usada por %u, %o, %x, %X, %p en scanf.
unsigned int atoi_base_u(const char *s, int base) {
    if (*s == '+') s++;
    base = detect_base(&s, base);
    return parse_digits(&s, base);
}
