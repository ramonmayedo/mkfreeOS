#include <stdio.h>

//echo — imprime argv[1..argc-1] separados por espacio, con newline final.
int main(int argc, char* argv[]) {
    for (int i = 1; i < argc; i++) {
        if (i > 1) printf(" ");
        printf("%s", argv[i]);
    }
    printf("\n");
    return 0;
}
