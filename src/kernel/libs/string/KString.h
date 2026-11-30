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

#ifndef KSTRING_H
#define KSTRING_H
#include "../../defines/types.h"

class KString {
public:
    KString();
    char* strCopy(char* adest, const char *asource, int amaxLength);
    int strCmp(const char* astring1, const char *astring2, int asize);
    int strLenght(const char* astring);

    //Igualdad estricta de dos cadenas null-terminated. Compara byte a byte
    //hasta el primer '\0' de cualquiera de las dos.
    static bool equals(const char* a, const char* b) {
        while (*a && *b) { if (*a != *b) return false; a++; b++; }
        return *a == *b;
    }

    //Longitud de una cadena null-terminated (sin tope). Retorna 0 si s es null.
    static u32  length(const char* s);

    //Igualdad acotada — compara exactamente n bytes de a con n bytes de b.
    //No exige que sean null-terminated dentro de esos n bytes. Retorna false
    //si a o b son null.
    static bool equalsN(const char* a, const char* b, u32 n);

    //True si s empieza por prefix (byte a byte hasta '\0' de prefix). Usado
    //por los resolvers del CPathRouter para detectar su prefijo.
    static bool startsWith(const char* s, const char* prefix);

    //Copia src en dst byte a byte hasta '/' o '\0', maximo max chars + null.
    //Retorna puntero al delimitador encontrado (o al '\0' final).
    static const char* copyToken(const char* src, char* dst, u32 max = 63) {
        u32 i = 0;
        while (src[i] && src[i] != '/' && i < max) { dst[i] = src[i]; i++; }
        dst[i] = 0;
        return src + i;
    }
private:

};


class String {
public:
    String()              { data[0] = 0; }
    String(const char *s) { KString cs; cs.strCopy(data, s, 64); }
    bool operator==(const String &o) const {
        KString cs; return cs.strCmp(data, o.data, 64) == 0;
    }
    const char *c_str() const { return data; }
private:
    char data[64];
};

#endif
