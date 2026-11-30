#include <stdio.h>
#include <ctype.h>

//wc <file> — cuenta lineas, palabras y bytes.
int main(int argc, char* argv[]) {
    if (argc < 2) {
        printf("usage: wc <file>\n");
        return 1;
    }
    FILE* f = fopen(argv[1], "r");
    if (!f) {
        printf("wc: cannot open \"%s\"\n", argv[1]);
        return 1;
    }
    int lines = 0, words = 0, bytes = 0;
    int inWord = 0;
    int c;
    while ((c = fgetc(f)) != EOF) {
        bytes++;
        if (c == '\n') lines++;
        if (c == ' ' || c == '\t' || c == '\n') {
            inWord = 0;
        } else if (!inWord) {
            inWord = 1;
            words++;
        }
    }
    fclose(f);
    printf(" %d %d %d %s\n", lines, words, bytes, argv[1]);
    return 0;
}
