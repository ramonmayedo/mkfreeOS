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

//Motor de conversion entero->string. Interno a stdio/ — solo lo usa print.cc.
//Motor 32-bit (unsigned int). Cuando el kernel migre a x64 y haya soporte
//libgcc/soft-div para __udivdi3/__umoddi3, ampliar a `unsigned long long`
//para soportar %ld/%lld/%p en 64-bit. Hoy en freestanding sin libgcc, 32-bit
//es la unica opcion que enlaza.
#include "convert.h"

static const char digits[16] = {
    '0','1','2','3','4','5','6','7',
    '8','9','A','B','C','D','E','F'
};

//Motor unico. sign_offset indica si string[0] ya tiene '-' (para POSIX
//padding: el signo cuenta dentro del width). Retorna chars escritos sin NUL.
static int uintToChar_max(unsigned int num, char *string,
                          unsigned base, unsigned width,
                          unsigned sign_offset) {
    if (base < 2 || base > 16) { string[sign_offset] = 0; return (int) sign_offset; }

    char buffer[32];                    //uint32 en base 2 = 32 digitos
    unsigned index = 0;

    while (num >= base) {
        buffer[index++] = digits[num % base];
        num /= base;
    }
    buffer[index++] = digits[num];

    //Padding POSIX: el signo (si existe) cuenta dentro del width.
    while (index + sign_offset < width) buffer[index++] = '0';

    unsigned out = sign_offset;
    while (index > 0) string[out++] = buffer[--index];
    string[out] = 0;
    return (int) out;
}

//Wrapper signed. Extrae magnitud sin UB para INT_MIN y delega al motor.
//Hex negativo se trata como bit-pattern unsigned (%x de -1 = FFFFFFFF).
int intToChar(int num, char *string, unsigned base, unsigned width) {
    unsigned sign_offset = 0;
    unsigned int magnitude;

    if (num < 0 && base != 16) {
        sign_offset = 1;
        string[0] = '-';
        //INT_MIN-safe: -(num+1)+1 evita UB con -2147483648.
        magnitude = (unsigned int)(-(num + 1)) + 1u;
    } else {
        magnitude = (unsigned int) num;
    }
    return uintToChar_max(magnitude, string, base, width, sign_offset);
}

int IntToStrChar(int num, char *string) {
    return intToChar(num, string, 10, 0);
}

int IntToHexChar(int num, char *string, unsigned width) {
    return intToChar(num, string, 16, width);
}

int UIntToStrChar(unsigned int num, char *string) {
    return uintToChar_max(num, string, 10, 0, 0);
}
