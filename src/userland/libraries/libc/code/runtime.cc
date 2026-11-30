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

//Cada aplicacion userspace declara `int main(int argc, char *argv[])` y
//nada mas: _start la invoca y le pasa el exit code a exit(). Convencion
//POSIX estandar.
//
//Este .o se archiva en library.lib; el linker resuelve _start como entry
//point del ELF y trae runtime.o automaticamente al enlace.

#include "../includes/stdio.h"
#include "../includes/unistd.h"

//Simbolos exportados por el linker script del userland (sbss/ebss delimitan
//el segmento .bss que hay que cerar antes de correr code).
extern "C" unsigned char sbss;
extern "C" unsigned char ebss;

extern "C" {

//Streams estandar — definicion unica del programa. Los .cc que hacen
//`extern FILE *stdout;` desde <stdio.h> se resuelven aqui.
FILE *stdin  = 0;
FILE *stdout = 0;
FILE *stderr = 0;

//La aplicacion la define; runtime la invoca desde _start.
int main(int argc, char *argv[]);

void _start(int argc, char *argv[]) {
    //Cero .bss antes de nada: el kernel copia memsz bytes crudos del ELF sin
    //distinguir la parte .bss del segmento data, asi que los globales quedan
    //con basura si no lo hacemos aqui.
    for (unsigned char *p = &sbss; p < &ebss; p++) *p = 0;

    //Streams estandar sobre los fds 0/1/2 heredados del padre.
    stdin  = fdopen(0, "r");
    stdout = fdopen(1, "w");
    stderr = fdopen(2, "w");
    //FILE_STATIC: fclose(stdin/stdout/stderr) solo hace flush, no libera ni
    //cierra fd. Evita romper printf/scanf posteriores.
    if (stdin)  stdin->flags  |= FILE_STATIC;
    if (stdout) stdout->flags |= FILE_STATIC;
    if (stderr) stderr->flags |= FILE_STATIC;

    int r = main(argc, argv);
    exit(r);
}

}   //extern "C"
