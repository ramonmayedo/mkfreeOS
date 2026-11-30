#include <stdio.h>

//pwd — imprime el cwd que el shell le pasa como argv[1].
int main(int argc, char* argv[]) {
    printf("%s\n", (argc > 1) ? argv[1] : "");
    return 0;
}
