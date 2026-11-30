//Demo: server AF_LOCAL/SOCK_STREAM que escucha "/svc/echo" y hace echo.
//Uso: exec servertest &   (queda bloqueado en accept + recv)

#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include <sys/socket.h>

int main() {
    int s = socket(AF_LOCAL, SOCK_STREAM, 0);
    if (s < 0) { printf("[SRV] socket() fallo\n"); return 1; }

    struct sockaddr addr;
    addr.sa_family = AF_LOCAL;
    strcpy(addr.sa_data, "/svc/echo");

    if (bind(s, &addr, sizeof(addr)) < 0)   { printf("[SRV] bind fallo\n");   return 1; }
    if (listen(s, 4) < 0)                    { printf("[SRV] listen fallo\n"); return 1; }
    printf("[SRV] escuchando en /svc/echo\n");

    int c = accept(s, 0, 0);
    if (c < 0) { printf("[SRV] accept fallo\n"); return 1; }
    printf("[SRV] cliente aceptado fd=%d\n", c);

    char buf[64] = {0};
    int n = recv(c, buf, sizeof(buf) - 1, 0);
    if (n <= 0) { printf("[SRV] recv fallo n=%d\n", n); close(c); close(s); return 1; }
    buf[n] = 0;
    printf("[SRV] recibi %d bytes: '%s'\n", n, buf);

    send(c, buf, n, 0);
    printf("[SRV] echoed %d bytes\n", n);

    close(c);
    close(s);
    return 0;
}
