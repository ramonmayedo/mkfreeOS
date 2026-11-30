#include <stdio.h>
#include <fcntl.h>
#include <unistd.h>

//touch <path> — crea un archivo vacio si no existe. Sin cambio de mtime
//sobre archivos existentes (kernel no expone utime).
int main(int argc, char* argv[]) {
    if (argc < 2) {
        printf("usage: touch <path>\n");
        return 1;
    }
    int fd = open(argv[1], O_WRONLY | O_CREAT);
    if (fd < 0) {
        printf("touch: cannot create \"%s\"\n", argv[1]);
        return 1;
    }
    close(fd);
    return 0;
}
