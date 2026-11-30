#include <stdio.h>
#include <stdlib.h>
#include <string.h>

//tail [-n N] <file> — imprime ultimas N lineas (default 10).
//Impl simple: cargar todo, contar '\n', imprimir desde offset.
int main(int argc, char* argv[]) {
    int n = 10;
    int argi = 1;
    if (argc >= 3 && strcmp(argv[1], "-n") == 0) {
        n = atoi(argv[2]);
        argi = 3;
    }
    if (argi >= argc) {
        printf("usage: tail [-n N] <file>\n");
        return 1;
    }
    FILE* f = fopen(argv[argi], "r");
    if (!f) {
        printf("tail: cannot open \"%s\"\n", argv[argi]);
        return 1;
    }
    //Contar total de lineas.
    int totalLines = 0;
    int c;
    while ((c = fgetc(f)) != EOF) if (c == '\n') totalLines++;
    //Reset y skip a la linea "totalLines - n".
    fseek(f, 0, SEEK_SET);
    int skip = totalLines - n;
    if (skip < 0) skip = 0;
    while (skip > 0 && (c = fgetc(f)) != EOF) {
        if (c == '\n') skip--;
    }
    //Print resto.
    while ((c = fgetc(f)) != EOF) putchar(c);
    fclose(f);
    return 0;
}
