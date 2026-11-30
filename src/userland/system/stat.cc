#include <stdio.h>
#include <fcntl.h>
#include <unistd.h>

//stat <path> — imprime size del archivo (via lseek END).
//MVP: sin type/mtime (requeriria syscall fstat completo).
int main(int argc, char* argv[]) {
    if (argc < 2) {
        printf("usage: stat <path>\n");
        return 1;
    }
    int fd = open(argv[1], O_RDONLY);
    if (fd < 0) {
        printf("stat: \"%s\" not found\n", argv[1]);
        return 1;
    }
    off_t size = lseek(fd, 0, SEEK_END);
    close(fd);
    printf(" File: %s\n Size: %d bytes\n", argv[1], (int) size);
    return 0;
}
