#include <stdio.h>
#include <string.h>

//grep <pattern> <file> — imprime lineas que contienen pattern (substring).
//Sin regex — solo match literal.
int main(int argc, char* argv[]) {
    if (argc < 3) {
        printf("usage: grep <pattern> <file>\n");
        return 1;
    }
    const char* pattern = argv[1];
    FILE* f = fopen(argv[2], "r");
    if (!f) {
        printf("grep: cannot open \"%s\"\n", argv[2]);
        return 1;
    }
    char line[1024];
    while (fgets(line, sizeof(line), f)) {
        if (strstr(line, pattern)) {
            printf("%s", line);
            //fgets deja el '\n' si cabe; sino, agregamos uno.
            int len = strlen(line);
            if (len == 0 || line[len - 1] != '\n') putchar('\n');
        }
    }
    fclose(f);
    return 0;
}
