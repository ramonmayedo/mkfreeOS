#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>

//sleep N — pausa N segundos. sleep() de libc va a syscall del kernel.
int main(int argc, char* argv[]) {
    if (argc < 2) {
        printf("usage: sleep <seconds>\n");
        return 1;
    }
    int secs = atoi(argv[1]);
    if (secs < 0) secs = 0;
    sleep((unsigned) secs);
    return 0;
}
