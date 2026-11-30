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

#include <stdio.h>
#include <conio.h>
#include <string.h>
#include <unistd.h>

#define MAX_ARGS 16

char strToCat[255];

int main(int argc, char** argv) {
    if (argc <= 2) {
        printf("uso: exec <dir> <programa> [args...]\n");
        return 1;
    }

    int leng = strlen(argv[1]);
    strToCat[0] = 0x0;
    if (leng) {
        strcat(strToCat, argv[1]);
        int size = strlen(strToCat);
        if (size && strToCat[size - 1] != '/') {
            strToCat[size++] = '/';
            strToCat[size] = 0x0;
        }
    }
    strcat(strToCat, argv[2]);

    //Construir argv del child: argv[0] = "elf" (nombre del programa),
    //seguido por los args extra que recibio exec (argv[3]..argv[argc-1]).
    char* childArgv[MAX_ARGS + 1];
    int n = 0;
    childArgv[n++] = (char*) "elf";
    for (int i = 3; i < argc && n < MAX_ARGS; i++)
        childArgv[n++] = argv[i];
    childArgv[n] = 0;

    //Pasa nuestros fd0/1 (los que el shell nos dio) como stdio del hijo — el
    //kernel ya no hereda automaticamente.
    int isExec = execv_io(strToCat, childArgv, 0, 1);
    if (!isExec)
        printf("Ejecutable \"%s\" no valido\n", strToCat);
    return 0;
}
