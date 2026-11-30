#include <stdio.h>
#include <fcntl.h>
#include <unistd.h>

//cp <src> <dst> — copia byte a byte via open/read/write/close.
//Buffer 4KB. Sin manejo de directorios recursivos.
int main(int argc, char* argv[]) {
    if (argc < 3) {
        printf("usage: cp <src> <dst>\n");
        return 1;
    }
    int src = open(argv[1], O_RDONLY);
    if (src < 0) {
        printf("cp: cannot open \"%s\"\n", argv[1]);
        return 1;
    }
    int dst = open(argv[2], O_WRONLY | O_CREAT);
    if (dst < 0) {
        printf("cp: cannot create \"%s\"\n", argv[2]);
        close(src);
        return 1;
    }
    char buf[4096];
    ssize_t n;
    while ((n = read(src, buf, sizeof(buf))) > 0) {
        ssize_t off = 0;
        while (off < n) {
            ssize_t w = write(dst, buf + off, n - off);
            if (w <= 0) {
                printf("cp: write error\n");
                close(src); close(dst);
                return 1;
            }
            off += w;
        }
    }
    close(src);
    close(dst);
    return 0;
}
