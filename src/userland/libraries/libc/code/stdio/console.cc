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

//Console I/O — capa fina sobre stdout/stdin FILE. TODO pasa por fputc/fgetc
//para respetar el buffering coherente con printf/scanf. Evita el bug clasico
//de reordenamiento cuando un caller mezcla printf y putchar/puts sobre
//stdout bufferizado.
#include "../../includes/stdio.h"

extern FILE *stdin;
extern FILE *stdout;

int putchar(int c) {
    return fputc(c, stdout);
}

int getchar(void) {
    return fgetc(stdin);
}

int puts(const char *string) {
    //C89/C99: fputs(str, stdout) + '\n' al final. Retorna no-negativo en OK o EOF.
    if (fputs(string, stdout) == EOF) return EOF;
    if (putchar('\n') == EOF)         return EOF;
    return 0;
}

int fputs(const char *string, FILE* stream) {
    if (stream == 0 || string == 0) return EOF;
    while (*string) {
        if (fputc(*string++, stream) == EOF) return EOF;
    }
    //Sin fflush automatico — la decision de flushear queda en fclose/fflush
    //explicito o buffer lleno. Preserva el proposito del buffering.
    return 0;
}
