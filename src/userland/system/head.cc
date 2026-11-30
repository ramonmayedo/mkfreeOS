#include <stdio.h>
#include <stdlib.h>
#include <string.h>

//head [-n N] <file> — imprime primeras N lineas (default 10).
int main(int argc, char* argv[]) {
    int n = 10;
    int argi = 1;
    if (argc >= 3 && strcmp(argv[1], "-n") == 0) {
        n = atoi(argv[2]);
        argi = 3;
    }
    if (argi >= argc) {
        printf("usage: head [-n N] <file>\n");
        return 1;
    }
    FILE* f = fopen(argv[argi], "r");
    if (!f) {
        printf("head: cannot open \"%s\"\n", argv[argi]);
        return 1;
    }
    int lines = 0;
    int c;
    while (lines < n && (c = fgetc(f)) != EOF) {
        putchar(c);
        if (c == '\n') lines++;
    }
    fclose(f);
    return 0;
}
