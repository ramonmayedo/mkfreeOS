#include <stdio.h>
#include <unistd.h>
#include <fcntl.h>
#include <string.h>
#include <prettyjson.h>

#define STDOUT 1

//cat <path> — imprime el archivo. Si empieza por `{` o `[`, delega al
//pretty-printer JSON de libc; sino, escribe raw al stdout.
int main(int argc, char** argv) {
    if (argc < 2) {
        const char* uso = "uso: cat <path>\n";
        write(STDOUT, uso, strlen(uso));
        return 1;
    }

    int fd = open(argv[1], O_RDONLY);
    if (fd <= 0) {
        const char* err = "error: no se puede abrir el archivo\n";
        write(STDOUT, err, strlen(err));
        return 1;
    }

    //Bufferizar todo el contenido — la deteccion JSON necesita el primer char
    //no-ws antes de decidir si formatear. Growth x2 con new/copy/delete.
    int   cap = 512;
    char* buf = new char[cap];
    int   len = 0;
    char  tmp[256];
    int   n;
    while ((n = read(fd, tmp, sizeof(tmp))) > 0) {
        if (len + n > cap) {
            int newCap = cap * 2;
            while (newCap < len + n) newCap *= 2;
            char* nb = new char[newCap];
            for (int i = 0; i < len; i++) nb[i] = buf[i];
            delete[] buf;
            buf = nb;
            cap = newCap;
        }
        for (int i = 0; i < n; i++) buf[len + i] = tmp[i];
        len += n;
    }
    close(fd);

    //Deteccion JSON: primer char no-ws == '{' o '['.
    int first = prettyJsonSkipWs(buf, 0, len);
    bool isJson = (first < len && (buf[first] == '{' || buf[first] == '['));

    if (isJson) {
        prettyJson(buf, len);
    } else {
        if (len > 0) write(STDOUT, buf, len);
        write(STDOUT, "\n", 1);
    }

    delete[] buf;
    return 0;
}
