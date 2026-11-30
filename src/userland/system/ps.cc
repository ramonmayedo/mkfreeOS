#include <stdio.h>
#include <unistd.h>
#include <fcntl.h>
#include <string.h>
#include <prettyjson.h>

#define STDOUT 1

//ps — lista procesos leyendo el mount virtual proc/. El kernel devuelve
//un array JSON con {pid, name, state, memory, ...} por proceso; ps lo
//formatea con el pretty-printer compartido de libc (mismo formato que
//`cat proc/`).
int main(int argc, char** argv) {
    (void) argc; (void) argv;

    int fd = open("proc/", O_RDONLY);
    if (fd < 0) {
        const char* err = "ps: cannot open proc/\n";
        write(STDOUT, err, strlen(err));
        return 1;
    }

    //Bufferizar todo — proc/ suele ser pequeño (pocos KB para <100 procs).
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

    prettyJson(buf, len);
    delete[] buf;
    return 0;
}
