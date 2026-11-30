#include <unistd.h>

//sync — flushea el cache del disco al hardware. Sin output.
int main(int argc, char* argv[]) {
    (void) argc; (void) argv;
    sync();
    return 0;
}
