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

//Lecturas linea-orientadas POSIX puras: fgets/gets. Sin echo — el echo
//es responsabilidad del terminal driver (en Linux real) o de la aplicacion
//que se muestra (en nuestro OS, sin capa TTY todavia).
#include "../../includes/stdio.h"
#include "../../includes/conio.h"

extern FILE *stdin;

char* fgets(char *string, int n, FILE* stream) {
    if (stream == 0 || n <= 0) return 0;
    if ((stream->flags & FILE_CAN_READ) == 0) { stream->error = 1; return 0; }
    int i;
    for (i = 0; i < n - 1; i++) {                 //n-1 deja hueco al NUL
        int c = fgetc(stream);
        if (c == EOF) break;
        string[i] = (char) c;
        if (c == CAR_JMPLINE) { i++; break; }     //incluye el newline en la cadena
    }
    if (i == 0 || ferror(stream)) return 0;
    string[i] = 0;
    return string;
}

char *gets(char *string) {
    //Wrapper POSIX sobre fgets(stdin). La firma gets(char*) no puede conocer
    //el tamaño del buffer; 4096 es un limite conservador. Sin echo — quien
    //quiera eco (shells interactivos) hace su propio getchar+putchar loop.
    return fgets(string, 4096, stdin);
}
